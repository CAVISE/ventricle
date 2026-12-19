"""Assertions over captured stdout/stderr files."""

import re
from dataclasses import dataclass
from pathlib import Path
from types import TracebackType
from typing import Callable, Iterator, Optional, Protocol

DEFAULT_ERROR_PATTERN = r'(?i)\b(error|warn|warning|fatal)\b'


class LineProvider(Protocol):
    """Anything that can yield log lines, without line terminators."""

    def lines(self) -> Iterator[str]: ...


class LogFile:
    """
    Provide the lines of a captured output file, read lazily one by one.

    It only reads; assertions live in @ref LogAssertions and @ref LogBatch.
    """

    def __init__(self, path: Path):
        self.path = path

    def lines(self) -> Iterator[str]:
        with self.path.open(encoding='utf-8', errors='backslashreplace') as file:
            for line in file:
                yield line.rstrip('\n')

    def __str__(self) -> str:
        return str(self.path)


@dataclass(frozen=True)
class _Expectation:
    """A condition on lines and how many lines must satisfy it."""

    predicate: Callable[[str], bool]
    description: str
    times: Optional[int] = None

    def failure(self, found: int) -> Optional[str]:
        """Return a failure message for the matched line count, or None."""
        if self.times is None:
            satisfied, expected = found > 0, 'at least 1'
        else:
            satisfied, expected = found == self.times, f'exactly {self.times}'

        if satisfied:
            return None
        return f'{self.description}: expected {expected}, found {found}'


class LogBatch:
    """
    Collect expectations and check them all in one pass when the block exits.

    Nothing is read until the context exits. An exception raised inside the
    block is propagated as is, without checking.

        with LogBatch(LogFile(path)) as batch:
            batch.assert_line('node started')
            batch.assert_contains('packet', times=2)
    """

    def __init__(
        self, source: LineProvider, error_pattern: str = DEFAULT_ERROR_PATTERN
    ):
        self._source = source
        self._error_pattern = error_pattern
        self._expectations: list[_Expectation] = []

    def __enter__(self) -> 'LogBatch':
        return self

    def __exit__(
        self,
        exc_type: Optional[type[BaseException]],
        exc: Optional[BaseException],
        traceback: Optional[TracebackType],
    ) -> None:
        if exc_type is None:
            self.verify()

    def assert_line(self, expected: str, times: Optional[int] = None) -> None:
        self._add(lambda line: line == expected, f'line {expected!r}', times)

    def assert_contains(self, substring: str, times: Optional[int] = None) -> None:
        self._add(lambda line: substring in line, f'substring {substring!r}', times)

    def assert_matches(self, pattern: str, times: Optional[int] = None) -> None:
        regex = re.compile(pattern)
        self._add(
            lambda line: regex.search(line) is not None, f'regex {pattern!r}', times
        )

    def assert_no_errors(self, pattern: Optional[str] = None) -> None:
        self.assert_matches(pattern or self._error_pattern, times=0)

    def verify(self) -> None:
        """Read the source once and raise one AssertionError listing all failures."""
        expectations = self._expectations_to_check()
        found = [0] * len(expectations)

        for line in self._source.lines():
            for index, expectation in enumerate(expectations):
                found[index] += int(expectation.predicate(line))

        failures = [
            message
            for expectation, count in zip(expectations, found)
            if (message := expectation.failure(count))
        ]
        if failures:
            raise AssertionError(f'in {self._source}:\n' + '\n'.join(failures))

    def _add(
        self, predicate: Callable[[str], bool], description: str, times: Optional[int]
    ) -> None:
        self._expectations.append(_Expectation(predicate, description, times))

    def _expectations_to_check(self) -> list[_Expectation]:
        return list(self._expectations)


class SuccessLogBatch(LogBatch):
    """A batch that also requires the log to contain no errors or warnings."""

    def __init__(
        self, source: LineProvider, error_pattern: str = DEFAULT_ERROR_PATTERN
    ):
        super().__init__(source, error_pattern)
        self.assert_no_errors()


class FailureLogBatch(LogBatch):
    """
    A batch for unhappy paths, normally used on stderr.

    With only_expected, every error line must also match one of the expectations.
    """

    def __init__(
        self,
        source: LineProvider,
        only_expected: bool = False,
        error_pattern: str = DEFAULT_ERROR_PATTERN,
    ):
        super().__init__(source, error_pattern)
        self._only_expected = only_expected

    def _expectations_to_check(self) -> list[_Expectation]:
        expectations = super()._expectations_to_check()
        if not self._only_expected:
            return expectations

        error = re.compile(self._error_pattern)
        expected = [expectation.predicate for expectation in expectations]
        unexpected = _Expectation(
            lambda line: error.search(line) is not None
            and not any(predicate(line) for predicate in expected),
            'unexpected error line',
            times=0,
        )
        return [*expectations, unexpected]


class LogAssertions:
    """
    Entry point for assertions over a line provider.

    Single assertions are checked immediately; batch factories return context
    managers that check everything once, on exit.

        log = LogAssertions(LogFile(path))
        log.assert_line('node started')
        with log.success_batch() as batch:
            batch.assert_contains('packet', times=2)
    """

    def __init__(
        self, source: LineProvider, error_pattern: str = DEFAULT_ERROR_PATTERN
    ):
        self._source = source
        self._error_pattern = error_pattern

    def assert_line(self, expected: str, times: Optional[int] = None) -> None:
        with self.batch() as batch:
            batch.assert_line(expected, times)

    def assert_contains(self, substring: str, times: Optional[int] = None) -> None:
        with self.batch() as batch:
            batch.assert_contains(substring, times)

    def assert_matches(self, pattern: str, times: Optional[int] = None) -> None:
        with self.batch() as batch:
            batch.assert_matches(pattern, times)

    def assert_no_errors(self, pattern: Optional[str] = None) -> None:
        with self.batch() as batch:
            batch.assert_no_errors(pattern)

    def batch(self) -> LogBatch:
        return LogBatch(self._source, self._error_pattern)

    def success_batch(self) -> SuccessLogBatch:
        return SuccessLogBatch(self._source, self._error_pattern)

    def failure_batch(self, only_expected: bool = False) -> FailureLogBatch:
        return FailureLogBatch(self._source, only_expected, self._error_pattern)
