"""Unit tests for ns-3 ASCII trace parser and assertion helpers."""

from __future__ import annotations

from pathlib import Path

import pytest

from ventricle.testing.ascii_trace import (
    AsciiTraceParser,
    TraceEventType,
    TraceLog,
    TraceParser,
)

SAMPLE_TRACE_LINES = [
    r"+ 1.01419 /NodeList/0/DeviceList/0/\$ns3::CsmaNetDevice/TxQueue/Enqueue ns3::EthernetHeader ( length/type=0x806, source=00:00:00:00:00:01, destination=ff:ff:ff:ff:ff:ff) ns3::ArpHeader (hardware type: Ethernet request source mac: 01-06-00:00:00:00:00:01 source ipv4: 10.1.1.1 dest ipv4: 10.1.1.2) Payload (size=18) ns3::EthernetTrailer (fcs=0)",
    r"- 1.01419 /NodeList/0/DeviceList/0/\$ns3::CsmaNetDevice/TxQueue/Dequeue ns3::EthernetHeader ( length/type=0x806, source=00:00:00:00:00:01, destination=ff:ff:ff:ff:ff:ff) ns3::ArpHeader (hardware type: Ethernet request source mac: 01-06-00:00:00:00:00:01 source ipv4: 10.1.1.1 dest ipv4: 10.1.1.2) Payload (size=18) ns3::EthernetTrailer (fcs=0)",
    r"r 1.01629 /NodeList/1/DeviceList/0/\$ns3::CsmaNetDevice/MacRx ns3::EthernetHeader ( length/type=0x806, source=00:00:00:00:00:01, destination=ff:ff:ff:ff:ff:ff) ns3::ArpHeader (hardware type: Ethernet request source mac: 01-06-00:00:00:00:00:01 source ipv4: 10.1.1.1 dest ipv4: 10.1.1.2) Payload (size=18) ns3::EthernetTrailer (fcs=0)",
    r"+ 1.0184 /NodeList/0/DeviceList/0/\$ns3::CsmaNetDevice/TxQueue/Enqueue ns3::EthernetHeader ( length/type=0x800, source=00:00:00:00:00:01, destination=00:00:00:00:00:02) ns3::Ipv4Header (tos 0x0 DSCP Default ECN Not-ECT ttl 64 id 0 protocol 17 offset (bytes) 0 flags [none] length: 540 10.1.1.1 > 10.1.1.2) ns3::UdpHeader (length: 520 49153 > 9) Payload (size=512) ns3::EthernetTrailer (fcs=0)",
    r"r 1.02129 /NodeList/1/DeviceList/0/\$ns3::CsmaNetDevice/MacRx ns3::EthernetHeader ( length/type=0x800, source=00:00:00:00:00:01, destination=00:00:00:00:00:02) ns3::Ipv4Header (tos 0x0 DSCP Default ECN Not-ECT ttl 64 id 0 protocol 17 offset (bytes) 0 flags [none] length: 540 10.1.1.1 > 10.1.1.2) ns3::UdpHeader (length: 520 49153 > 9) Payload (size=512) ns3::EthernetTrailer (fcs=0)",
]


def test_ascii_trace_parser_implements_protocol() -> None:
    parser: TraceParser = AsciiTraceParser()
    assert hasattr(parser, "parse_line")
    assert hasattr(parser, "parse_lines")
    assert hasattr(parser, "parse_file")


def test_parse_line_extracts_context_and_nested_headers() -> None:
    parser = AsciiTraceParser()
    event = parser.parse_line(SAMPLE_TRACE_LINES[3])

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


def test_parse_line_handles_non_device_trace_context() -> None:
    parser = AsciiTraceParser()
    line = "t 2.5 /NodeList/4/$ns3::Ipv4L3Protocol/Tx ns3::Ipv4Header (ttl 64 id 1 protocol 17 10.0.0.1 > 10.0.0.2) Payload (size=64)"
    event = parser.parse_line(line)

    assert event.event == TraceEventType.TRANSMIT
    assert event.node_id == 4
    assert event.device_id is None
    assert event.context.device_type is None
    assert event.context.trace_source == "$ns3::Ipv4L3Protocol/Tx"
    assert event.payload_size == 64


def test_parse_line_rejects_invalid_inputs() -> None:
    parser = AsciiTraceParser()

    with pytest.raises(ValueError, match="empty"):
        parser.parse_line("   ")

    with pytest.raises(ValueError, match="Malformed"):
        parser.parse_line("+ 1.0")

    with pytest.raises(ValueError, match="Unknown trace event type"):
        parser.parse_line("x 1.0 /NodeList/0/Tx ns3::Header (a=1)")

    with pytest.raises(ValueError, match="Invalid timestamp"):
        parser.parse_line("+ not_a_float /NodeList/0/Tx ns3::Header (a=1)")


def test_parse_file_skips_blank_lines(tmp_path: Path) -> None:
    trace_file = tmp_path / "sample.tr"
    trace_file.write_text(
        "\n".join([SAMPLE_TRACE_LINES[0], "", "   ", SAMPLE_TRACE_LINES[2]]),
        encoding="utf-8",
    )

    log = TraceLog.from_file(trace_file)
    assert len(log.events) == 2
    assert log.events[0].event == TraceEventType.ENQUEUE
    assert log.events[1].event == TraceEventType.RECEIVE


def test_tracelog_assertions_for_ip_and_headers() -> None:
    log = TraceLog.from_lines(SAMPLE_TRACE_LINES)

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


def test_tracelog_custom_predicate_for_non_ip_v2x_packets() -> None:
    v2x_lines = [
        "+ 0.100 /NodeList/0/DeviceList/0/$ns3::WaveNetDevice/Tx ns3::EthernetHeader (length/type=0x88dc, source=00:00:00:00:00:0a, destination=ff:ff:ff:ff:ff:ff) ns3::WsmpHeader (psid=32) Payload (size=120)",
        "r 0.102 /NodeList/1/DeviceList/0/$ns3::WaveNetDevice/Rx ns3::EthernetHeader (length/type=0x88dc, source=00:00:00:00:00:0a, destination=ff:ff:ff:ff:ff:ff) ns3::WsmpHeader (psid=32) Payload (size=120)",
    ]
    log = TraceLog.from_lines(v2x_lines)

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


def test_tracelog_assertions_raise_on_failure() -> None:
    drop_lines = SAMPLE_TRACE_LINES + [
        "d 1.050 /NodeList/1/DeviceList/0/$ns3::CsmaNetDevice/MacRxDrop ns3::EthernetHeader (length/type=0x800) Payload (size=512)"
    ]
    log = TraceLog.from_lines(drop_lines)

    with pytest.raises(AssertionError, match="found 1 drop"):
        log.assert_no_drops(node_id=1)

    with pytest.raises(AssertionError, match="Expected 5"):
        log.assert_packet_count(TraceEventType.RECEIVE, 5)

    with pytest.raises(AssertionError, match=r"No '\+' events matched"):
        log.assert_delivery(src_ip="10.1.1.99", dst_ip="10.1.1.2")
