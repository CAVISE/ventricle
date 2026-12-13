from pathlib import Path

import pytest
from testing.log_assertions import LogFile


@pytest.fixture
def log(tmp_path: Path) -> LogFile:
    path = tmp_path / 'stdout.txt'
    path.write_text('node started\nsent packet 1\nsent packet 2\n')
    return LogFile(path)


@pytest.fixture
def failed_log(tmp_path: Path) -> LogFile:
    path = tmp_path / 'stderr.txt'
    path.write_text('node started\n[ERROR] link down\nWarning: retrying\n')
    return LogFile(path)


def test_log_file_assert_line_passes_when_line_exists(log: LogFile):
    log.assert_line('node started')


def test_log_file_assert_line_fails_when_line_is_only_substring(log: LogFile):
    with pytest.raises(AssertionError, match='node'):
        log.assert_line('node')


def test_log_file_assert_contains_passes_when_substring_exists(log: LogFile):
    log.assert_contains('packet')


def test_log_file_assert_contains_fails_when_substring_is_missing(log: LogFile):
    with pytest.raises(AssertionError, match='received'):
        log.assert_contains('received')


def test_log_file_assert_matches_passes_when_regex_matches(log: LogFile):
    log.assert_matches(r'packet \d+')


def test_log_file_assert_matches_fails_when_regex_does_not_match(log: LogFile):
    with pytest.raises(AssertionError, match='dropped'):
        log.assert_matches(r'dropped \d+')


def test_log_file_assert_contains_passes_when_count_is_exact(log: LogFile):
    log.assert_contains('packet', times=2)


def test_log_file_assert_contains_fails_when_count_differs(log: LogFile):
    with pytest.raises(AssertionError, match='found 2'):
        log.assert_contains('packet', times=1)


def test_log_file_assert_line_passes_when_line_must_be_absent(log: LogFile):
    log.assert_line('node stopped', times=0)


def test_log_file_assert_matches_fails_when_too_few_lines_match(log: LogFile):
    with pytest.raises(AssertionError, match='found 2'):
        log.assert_matches(r'packet \d+', times=3)


def test_log_file_batch_passes_when_all_expectations_are_met(log: LogFile):
    with log.batch() as batch:
        batch.assert_line('node started')
        batch.assert_contains('packet', times=2)


def test_log_file_batch_reports_every_failed_expectation(log: LogFile):
    with pytest.raises(AssertionError) as error:
        with log.batch() as batch:
            batch.assert_line('node stopped')
            batch.assert_contains('packet', times=5)

    assert 'node stopped' in str(error.value)
    assert 'found 2' in str(error.value)


def test_log_file_batch_reads_file_once(log: LogFile, monkeypatch):
    calls = []
    read_lines = log.lines

    def counting_lines():
        calls.append(1)
        return read_lines()

    monkeypatch.setattr(log, 'lines', counting_lines)

    with log.batch() as batch:
        batch.assert_line('node started')
        batch.assert_contains('packet')

    assert len(calls) == 1


def test_log_file_batch_keeps_original_error_raised_inside_block(log: LogFile):
    with pytest.raises(RuntimeError):
        with log.batch() as batch:
            batch.assert_line('node stopped')
            raise RuntimeError


def test_log_file_assert_no_errors_passes_when_log_is_clean(log: LogFile):
    log.assert_no_errors()


def test_log_file_assert_no_errors_fails_on_errors_and_warnings(failed_log: LogFile):
    with pytest.raises(AssertionError, match='found 2'):
        failed_log.assert_no_errors()


def test_log_file_assert_no_errors_accepts_custom_pattern(failed_log: LogFile):
    failed_log.assert_no_errors(pattern='FATAL')


def test_log_file_success_batch_passes_when_log_is_clean(log: LogFile):
    with log.success_batch() as batch:
        batch.assert_line('node started')


def test_log_file_success_batch_fails_when_log_has_errors(failed_log: LogFile):
    with pytest.raises(AssertionError, match='found 2'):
        with failed_log.success_batch() as batch:
            batch.assert_line('node started')


def test_log_file_failure_batch_ignores_other_errors_by_default(failed_log: LogFile):
    with failed_log.failure_batch() as batch:
        batch.assert_contains('link down')


def test_log_file_failure_batch_passes_when_all_errors_are_expected(
    failed_log: LogFile,
):
    with failed_log.failure_batch(only_expected=True) as batch:
        batch.assert_contains('link down')
        batch.assert_contains('retrying')


def test_log_file_failure_batch_fails_on_unexpected_error(failed_log: LogFile):
    with pytest.raises(AssertionError, match='unexpected error'):
        with failed_log.failure_batch(only_expected=True) as batch:
            batch.assert_contains('link down')


def test_log_file_failure_batch_fails_when_expected_error_is_missing(log: LogFile):
    with pytest.raises(AssertionError, match='link down'):
        with log.failure_batch() as batch:
            batch.assert_contains('link down')


def test_log_file_assert_contains_reads_invalid_utf8(tmp_path: Path):
    path = tmp_path / 'stdout.txt'
    path.write_bytes(b'bad \xff byte\n')

    LogFile(path).assert_contains(r'bad \xff byte')
