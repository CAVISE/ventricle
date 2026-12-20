"""Unit tests for ns-3 ASCII trace parser and assertion helpers."""

from collections.abc import Iterator
from pathlib import Path

import pytest

from ventricle.testing.ascii_trace import (
    AsciiTraceParser,
    TraceEventType,
    TraceLog,
)


@pytest.fixture
def static_dir() -> Path:
    return Path(__file__).parent / "static"


@pytest.fixture
def csma_arp_udp_trace_lines(static_dir: Path) -> Iterator[list[str]]:
    with (static_dir / "csma_arp_udp_trace.txt").open() as handle:
        yield handle.read().splitlines()


@pytest.fixture
def csma_udp_enqueue_line(csma_arp_udp_trace_lines: list[str]) -> str:
    return csma_arp_udp_trace_lines[3]


@pytest.fixture
def ipv4_transmit_line(static_dir: Path) -> Iterator[str]:
    with (static_dir / "ipv4_transmit_trace.txt").open() as handle:
        yield handle.read().strip()


@pytest.fixture
def wave_wsmp_trace_lines(static_dir: Path) -> Iterator[list[str]]:
    with (static_dir / "wave_wsmp_trace.txt").open() as handle:
        yield handle.read().splitlines()


@pytest.fixture
def csma_mac_rx_drop_trace_lines(static_dir: Path) -> Iterator[list[str]]:
    with (static_dir / "csma_mac_rx_drop_trace.txt").open() as handle:
        yield handle.read().splitlines()


def test_parse_line_extracts_context_and_nested_headers(
    csma_udp_enqueue_line: str,
) -> None:
    parser = AsciiTraceParser()
    event = parser.parse_line(csma_udp_enqueue_line)

    assert event.event == TraceEventType.ENQUEUE
    assert event.timestamp == pytest.approx(1.0184)
    assert event.node_id == 0
    assert event.device_id == 0
    assert event.context.device_type == "ns3::CsmaNetDevice"
    assert event.context.trace_source == "TxQueue/Enqueue"
    assert event.payload_size == 512

    ipv4 = event.get_header("ns3::Ipv4Header")
    assert ipv4 is not None
    assert "offset (bytes) 0" in ipv4.raw_body
    assert ipv4.fields["src"] == "10.1.1.1"
    assert ipv4.fields["dst"] == "10.1.1.2"
    assert ipv4.fields["protocol"] == "17"
    assert ipv4.fields["ttl"] == "64"

    udp = event.get_header("ns3::UdpHeader")
    assert udp is not None
    assert udp.fields["src"] == "49153"
    assert udp.fields["dst"] == "9"


def test_parse_line_handles_transmit_events(ipv4_transmit_line: str) -> None:
    parser = AsciiTraceParser()
    event = parser.parse_line(ipv4_transmit_line)

    assert event.event == TraceEventType.TRANSMIT
    assert event.node_id == 4
    assert event.device_id is None
    assert event.context.device_type is None
    assert event.context.trace_source == "$ns3::Ipv4L3Protocol/Tx"
    assert event.payload_size == 64


def test_parse_line_rejects_invalid_inputs() -> None:
    parser = AsciiTraceParser()

    with pytest.raises(ValueError, match="Malformed"):
        parser.parse_line("   ")

    with pytest.raises(ValueError, match="Malformed"):
        parser.parse_line("+ 1.0")

    with pytest.raises(ValueError, match="Unknown trace event type"):
        parser.parse_line("x 1.0 /NodeList/0/Tx ns3::Header (a=1)")

    with pytest.raises(ValueError, match="Invalid timestamp"):
        parser.parse_line("+ not_a_float /NodeList/0/Tx ns3::Header (a=1)")


def test_parse_lines_skips_blank_lines(csma_arp_udp_trace_lines: list[str]) -> None:
    lines = [csma_arp_udp_trace_lines[0], "", "   ", csma_arp_udp_trace_lines[2]]

    log = TraceLog.from_lines(lines)
    assert len(log.events) == 2
    assert log.events[0].event == TraceEventType.ENQUEUE
    assert log.events[1].event == TraceEventType.RECEIVE


def test_tracelog_assertions_for_ip_and_headers(
    csma_arp_udp_trace_lines: list[str],
) -> None:
    log = TraceLog.from_lines(csma_arp_udp_trace_lines)

    log.assert_no_drops()
    log.assert_packet_count(TraceEventType.ENQUEUE, 2)
    log.assert_packet_count(
        TraceEventType.RECEIVE, 1, predicate=lambda ev: ev.has_header("ns3::UdpHeader")
    )

    log.assert_delivery(src_ip="10.1.1.1", dst_ip="10.1.1.2", protocol="ns3::UdpHeader")
    log.assert_delivery_with_headers(
        expected_headers={
            "ns3::EthernetHeader": {
                "length/type": "0x800",
                "destination": "00:00:00:00:00:02",
            },
            "ns3::Ipv4Header": {"src": "10.1.1.1", "dst": "10.1.1.2", "ttl": "64"},
            "ns3::UdpHeader": {"src": "49153", "dst": "9"},
        }
    )


def test_tracelog_custom_predicate_for_wave_wsmp_packets(
    wave_wsmp_trace_lines: list[str],
) -> None:
    log = TraceLog.from_lines(wave_wsmp_trace_lines)

    log.assert_custom_delivery(
        tx_predicate=lambda ev: (
            ev.node_id == 0
            and ev.has_header("ns3::WsmpHeader")
            and ev.get_header("ns3::WsmpHeader").fields.get("psid") == "32"  # type: ignore[union-attr]
        ),
        rx_predicate=lambda ev: (
            ev.node_id == 1
            and ev.has_header("ns3::WsmpHeader")
            and ev.payload_size == 120
        ),
    )

    with pytest.raises(AssertionError, match=r"No '\+' events matched"):
        log.assert_custom_delivery(
            tx_predicate=lambda ev: (
                ev.node_id == 0
                and ev.has_header("ns3::WsmpHeader")
                and ev.get_header("ns3::WsmpHeader").fields.get("psid") == "99"  # type: ignore[union-attr]
            ),
        )

    with pytest.raises(AssertionError, match=r"Expected at least 1 'r' event"):
        log.assert_custom_delivery(
            tx_predicate=lambda ev: ev.node_id == 0
            and ev.has_header("ns3::WsmpHeader"),
            rx_predicate=lambda ev: ev.node_id == 99
            and ev.has_header("ns3::WsmpHeader"),
        )


def test_tracelog_assertions_raise_on_failure(
    csma_mac_rx_drop_trace_lines: list[str],
) -> None:
    log = TraceLog.from_lines(csma_mac_rx_drop_trace_lines)

    with pytest.raises(AssertionError, match="found 1 drop"):
        log.assert_no_drops(node_id=1)

    with pytest.raises(AssertionError, match="Expected 5"):
        log.assert_packet_count(TraceEventType.RECEIVE, 5)

    with pytest.raises(AssertionError, match=r"No '\+' events matched"):
        log.assert_delivery(src_ip="10.1.1.99", dst_ip="10.1.1.2")
