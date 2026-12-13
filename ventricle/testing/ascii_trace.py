"""ASCII trace parser and assertion helpers for ns-3 simulation outputs."""

from __future__ import annotations

import re
from collections.abc import Callable, Iterable, Mapping
from dataclasses import dataclass, field
from enum import StrEnum
from pathlib import Path
from typing import Protocol, runtime_checkable


class TraceEventType(StrEnum):
    """Supported packet trace event types in ns-3 ASCII traces."""

    ENQUEUE = "+"
    DEQUEUE = "-"
    RECEIVE = "r"
    DROP = "d"
    TRANSMIT = "t"


@dataclass
class TraceContext:
    """Parsed ns-3 trace source object path."""

    raw_path: str
    trace_source: str
    node_id: int | None = None
    device_id: int | None = None
    device_type: str | None = None


@dataclass
class PacketChunk:
    """A single header, payload, or trailer block inside a trace record."""

    name: str
    raw_body: str
    fields: dict[str, str] = field(default_factory=dict)


@dataclass
class TraceEvent:
    """A single parsed record from an ns-3 trace."""

    event: TraceEventType
    timestamp: float
    context: TraceContext
    chunks: list[PacketChunk] = field(default_factory=list)
    raw_line: str = ""

    @property
    def node_id(self) -> int | None:
        return self.context.node_id

    @property
    def device_id(self) -> int | None:
        return self.context.device_id

    @property
    def payload_size(self) -> int | None:
        payload = self.get_header("Payload")
        if payload is None:
            return None
        size_str = payload.fields.get("size")
        return int(size_str) if size_str is not None and size_str.isdigit() else None

    def has_header(self, name: str) -> bool:
        return self.get_header(name) is not None

    def get_header(self, name: str) -> PacketChunk | None:
        for chunk in self.chunks:
            if chunk.name == name:
                return chunk
        return None


@runtime_checkable
class TraceParser(Protocol):
    """Protocol for trace parsers supporting different trace output formats."""

    def parse_line(self, line: str) -> TraceEvent:
        """Parse a single trace record line."""
        ...

    def parse_lines(self, lines: Iterable[str]) -> list[TraceEvent]:
        """Parse an iterable of trace lines, skipping blank lines."""
        ...

    def parse_file(self, path: Path | str) -> list[TraceEvent]:
        """Read and parse all trace records from a file."""
        ...


class AsciiTraceParser:
    """Parser for ns-3 ASCII trace files."""

    _NODE_RE = re.compile(r"^/NodeList/(\d+)(?:/(.*))?$")
    _DEVICE_RE = re.compile(r"^DeviceList/(\d+)(?:/(.*))?$")
    _KV_EQ_RE = re.compile(r"([A-Za-z0-9_./-]+)=([^\s,)]+)")
    _FLOW_RE = re.compile(r"([^\s()]+)\s*>\s*([^\s()]+)")

    def parse_line(self, line: str) -> TraceEvent:
        stripped = line.strip()
        if not stripped:
            raise ValueError("Cannot parse an empty trace line")

        parts = stripped.split(maxsplit=3)
        if len(parts) < 3:
            raise ValueError(f"Malformed ns-3 ASCII trace line: {stripped!r}")

        event_token, timestamp_token, raw_path = parts[0], parts[1], parts[2]
        packet_segment = parts[3] if len(parts) == 4 else ""

        try:
            event_type = TraceEventType(event_token)
        except ValueError as exc:
            raise ValueError(f"Unknown trace event type: {event_token!r}") from exc

        try:
            timestamp = float(timestamp_token)
        except ValueError as exc:
            raise ValueError(
                f"Invalid timestamp in trace line: {timestamp_token!r}"
            ) from exc

        context = self._parse_context(raw_path)
        chunks = self._scan_chunks(packet_segment) if packet_segment else []

        return TraceEvent(
            event=event_type,
            timestamp=timestamp,
            context=context,
            chunks=chunks,
            raw_line=stripped,
        )

    def parse_lines(self, lines: Iterable[str]) -> list[TraceEvent]:
        events: list[TraceEvent] = []
        for line in lines:
            if line.strip():
                events.append(self.parse_line(line))
        return events

    def parse_file(self, path: Path | str) -> list[TraceEvent]:
        file_path = Path(path)
        with file_path.open(encoding="utf-8") as handle:
            return self.parse_lines(handle)

    def _parse_context(self, raw_path: str) -> TraceContext:
        normalized = raw_path.replace(r"\$", "$")
        node_id: int | None = None
        device_id: int | None = None
        device_type: str | None = None
        remainder = normalized

        node_match = self._NODE_RE.match(remainder)
        if node_match:
            node_id = int(node_match.group(1))
            remainder = node_match.group(2) or ""

        device_match = self._DEVICE_RE.match(remainder)
        if device_match:
            device_id = int(device_match.group(1))
            remainder = device_match.group(2) or ""
            if remainder.startswith("$"):
                type_part, _, rest = remainder.partition("/")
                device_type = type_part.lstrip("$")
                remainder = rest

        trace_source = remainder or normalized
        return TraceContext(
            raw_path=raw_path,
            trace_source=trace_source,
            node_id=node_id,
            device_id=device_id,
            device_type=device_type,
        )

    def _scan_chunks(self, packet_segment: str) -> list[PacketChunk]:
        chunks: list[PacketChunk] = []
        idx = 0
        length = len(packet_segment)

        while idx < length:
            while idx < length and packet_segment[idx].isspace():
                idx += 1
            if idx >= length:
                break

            open_paren = packet_segment.find("(", idx)
            if open_paren == -1:
                break

            name = packet_segment[idx:open_paren].strip()
            depth = 1
            cursor = open_paren + 1

            while cursor < length and depth > 0:
                ch = packet_segment[cursor]
                if ch == "(":
                    depth += 1
                elif ch == ")":
                    depth -= 1
                cursor += 1

            raw_body = packet_segment[open_paren + 1 : cursor - 1].strip()
            fields = self._parse_fields(name, raw_body)
            chunks.append(PacketChunk(name=name, raw_body=raw_body, fields=fields))
            idx = cursor

        return chunks

    def _parse_fields(self, name: str, raw_body: str) -> dict[str, str]:
        fields: dict[str, str] = {}

        for match in self._KV_EQ_RE.finditer(raw_body):
            fields[match.group(1)] = match.group(2)

        flow_match = self._FLOW_RE.search(raw_body)
        if flow_match:
            fields.setdefault("src", flow_match.group(1))
            fields.setdefault("dst", flow_match.group(2))

        if name == "ns3::Ipv4Header":
            self._extract_tokens(
                raw_body, ("tos", "DSCP", "ECN", "ttl", "id", "protocol"), fields
            )
        elif name == "ns3::ArpHeader":
            self._extract_colon_labels(
                raw_body,
                ("source mac", "source ipv4", "dest mac", "dest ipv4"),
                fields,
            )

        return fields

    @staticmethod
    def _extract_tokens(
        raw_body: str, keys: tuple[str, ...], target: dict[str, str]
    ) -> None:
        tokens = raw_body.split()
        for idx, token in enumerate(tokens[:-1]):
            if token in keys:
                target.setdefault(token, tokens[idx + 1])

    @staticmethod
    def _extract_colon_labels(
        raw_body: str, labels: tuple[str, ...], target: dict[str, str]
    ) -> None:
        for label in labels:
            pattern = re.compile(rf"{re.escape(label)}:\s*([^\s)]+)")
            match = pattern.search(raw_body)
            if match:
                target.setdefault(label.replace(" ", "_"), match.group(1))


EventPredicate = Callable[[TraceEvent], bool]


class TraceLog:
    """Wrapper around parsed trace events providing filtering and test assertions."""

    def __init__(self, events: Iterable[TraceEvent]) -> None:
        self.events: list[TraceEvent] = list(events)

    @classmethod
    def from_file(cls, path: Path | str, parser: TraceParser | None = None) -> TraceLog:
        active_parser = parser if parser is not None else AsciiTraceParser()
        return cls(active_parser.parse_file(path))

    @classmethod
    def from_lines(
        cls, lines: Iterable[str], parser: TraceParser | None = None
    ) -> TraceLog:
        active_parser = parser if parser is not None else AsciiTraceParser()
        return cls(active_parser.parse_lines(lines))

    def filter(self, predicate: EventPredicate) -> TraceLog:
        return TraceLog(ev for ev in self.events if predicate(ev))

    def filter_by_event(self, event: TraceEventType | str) -> TraceLog:
        target = TraceEventType(event)
        return self.filter(lambda ev: ev.event == target)

    def filter_by_node(self, node_id: int) -> TraceLog:
        return self.filter(lambda ev: ev.node_id == node_id)

    def filter_by_protocol(self, header_name: str) -> TraceLog:
        return self.filter(lambda ev: ev.has_header(header_name))

    def assert_no_drops(
        self,
        node_id: int | None = None,
        predicate: EventPredicate | None = None,
    ) -> None:
        drops = self.filter_by_event(TraceEventType.DROP)
        if node_id is not None:
            drops = drops.filter_by_node(node_id)
        if predicate is not None:
            drops = drops.filter(predicate)

        if drops.events:
            sample = "\n".join(ev.raw_line for ev in drops.events[:5])
            raise AssertionError(
                f"Expected no dropped packets, but found {len(drops.events)} drop(s):\n{sample}"
            )

    def assert_packet_count(
        self,
        event: TraceEventType | str,
        expected_count: int,
        predicate: EventPredicate | None = None,
    ) -> None:
        matched = self.filter_by_event(event)
        if predicate is not None:
            matched = matched.filter(predicate)

        actual = len(matched.events)
        if actual != expected_count:
            raise AssertionError(
                f"Expected {expected_count} '{event}' event(s), but found {actual}."
            )

    def assert_delivery(
        self,
        src_ip: str,
        dst_ip: str,
        protocol: str | None = None,
        tx_event: TraceEventType | str = TraceEventType.ENQUEUE,
        rx_event: TraceEventType | str = TraceEventType.RECEIVE,
    ) -> None:
        expected_headers: dict[str, dict[str, str] | None] = {
            "ns3::Ipv4Header": {"src": src_ip, "dst": dst_ip},
        }
        if protocol is not None:
            expected_headers[protocol] = None

        self.assert_delivery_with_headers(
            expected_headers=expected_headers,
            tx_event=tx_event,
            rx_event=rx_event,
        )

    def assert_delivery_with_headers(
        self,
        expected_headers: Mapping[str, Mapping[str, str] | None],
        tx_event: TraceEventType | str = TraceEventType.ENQUEUE,
        rx_event: TraceEventType | str = TraceEventType.RECEIVE,
        predicate: EventPredicate | None = None,
        min_received: int = 1,
    ) -> None:
        """Assert that packets matching expected headers (and optional predicate) were sent and received."""

        def _matches(ev: TraceEvent) -> bool:
            if predicate is not None and not predicate(ev):
                return False
            for header_name, expected_fields in expected_headers.items():
                chunk = ev.get_header(header_name)
                if chunk is None:
                    return False
                if expected_fields:
                    for field_key, field_val in expected_fields.items():
                        if chunk.fields.get(field_key) != field_val:
                            return False
            return True

        self.assert_custom_delivery(
            tx_predicate=_matches,
            rx_predicate=_matches,
            tx_event=tx_event,
            rx_event=rx_event,
            min_received=min_received,
        )

    def assert_custom_delivery(
        self,
        tx_predicate: EventPredicate,
        rx_predicate: EventPredicate | None = None,
        tx_event: TraceEventType | str = TraceEventType.ENQUEUE,
        rx_event: TraceEventType | str = TraceEventType.RECEIVE,
        min_received: int = 1,
    ) -> None:
        """Assert delivery using user-supplied checking functions (for IP or non-IP/V2X protocols)."""
        effective_rx_predicate = (
            rx_predicate if rx_predicate is not None else tx_predicate
        )

        tx_matches = self.filter_by_event(tx_event).filter(tx_predicate).events
        if not tx_matches:
            raise AssertionError(
                f"No '{tx_event}' events matched the transmission predicate."
            )

        rx_matches = (
            self.filter_by_event(rx_event).filter(effective_rx_predicate).events
        )
        if len(rx_matches) < min_received:
            raise AssertionError(
                f"Expected at least {min_received} '{rx_event}' event(s) matching the receive "
                f"predicate, but found {len(rx_matches)} (sent: {len(tx_matches)})."
            )
