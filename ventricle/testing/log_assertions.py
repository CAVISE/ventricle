"""Assertions over captured stdout/stderr files."""

import re
from contextlib import contextmanager
from pathlib import Path
from typing import Callable, Iterator, Optional, TypeAlias

# Line predicate, description for the error message and required match count.
_Expectation: TypeAlias = tuple[Callable[[str], bool], str, Optional[int]]
DEFAULT_ERROR_PATTERN = r'(?i)\b(error|warn|warning|fatal)\b'


class _LogAssertions:
    """Assertions shared by immediate and batched checks."""

    def assert_line(self, expected: str, times: Optional[int] = None) -> None:
        self._expect((lambda line: line == expected, f'line {expected!r}', times))

    def assert_contains(self, substring: str, times: Optional[int] = None) -> None:
        self._expect(
            (lambda line: substring in line, f'substring {substring!r}', times)
        )

    def assert_matches(self, pattern: str, times: Optional[int] = None) -> None:
        regex = re.compile(pattern)
        self._expect(
            (lambda line: regex.search(line) is not None, f'regex {pattern!r}', times)
        )

    def assert_no_errors(self, pattern: str = DEFAULT_ERROR_PATTERN) -> None:
        self.assert_matches(pattern, times=0)

    def _expect(self, expectation: _Expectation) -> None:
        raise NotImplementedError


class LogBatch(_LogAssertions):
    """Collect expectations to be checked together."""

    def __init__(self):
        self.expectations: list[_Expectation] = []

    def _expect(self, expectation: _Expectation) -> None:
        self.expectations.append(expectation)


class LogFile(_LogAssertions):
    """
    A captured output file, read lazily line by line.

    Use assert_* for a single check, or a batch to check many in one pass:

        with LogFile(path).success_batch() as batch:
            batch.assert_contains('packet', times=2)
    """

    def __init__(self, path: Path):
        self.path = path

    def lines(self) -> Iterator[str]:
        with self.path.open(encoding='utf-8', errors='backslashreplace') as file:
            for line in file:
                yield line.rstrip('\n')

    @contextmanager
    def batch(self) -> Iterator[LogBatch]:
        """Check all expectations in one pass when the block exits."""
        batch = LogBatch()
        yield batch
        self._check(batch.expectations)

    @contextmanager
    def success_batch(
        self, error_pattern: str = DEFAULT_ERROR_PATTERN
    ) -> Iterator[LogBatch]:
        """Batch that also requires the log to have no errors or warnings."""
        with self.batch() as batch:
            batch.assert_no_errors(error_pattern)
            yield batch

    @contextmanager
    def failure_batch(
        self, only_expected: bool = False, error_pattern: str = DEFAULT_ERROR_PATTERN
    ) -> Iterator[LogBatch]:
        """
        Batch for unhappy paths, normally used on stderr.

        With only_expected, every error line must satisfy one of the expectations.
        """
        with self.batch() as batch:
            yield batch

            if only_expected:
                error = re.compile(error_pattern)
                expected = [predicate for predicate, _, _ in batch.expectations]
                batch._expect(
                    (
                        lambda line: error.search(line) is not None
                        and not any(predicate(line) for predicate in expected),
                        'unexpected error line',
                        0,
                    )
                )

    def _expect(self, expectation: _Expectation) -> None:
        self._check([expectation])

    def _check(self, expectations: list[_Expectation]) -> None:
        found = [0] * len(expectations)
        for line in self.lines():
            for index, (predicate, _, _) in enumerate(expectations):
                found[index] += predicate(line)

        failures = []
        for count, (_, description, times) in zip(found, expectations):
            passed = count > 0 if times is None else count == times
            if not passed:
                expected = 'at least 1' if times is None else f'exactly {times}'
                failures.append(f'{description}: expected {expected}, found {count}')

        if failures:
            raise AssertionError(f'in {self.path}:\n' + '\n'.join(failures))
