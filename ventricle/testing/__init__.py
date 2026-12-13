"""Common facilities for Ventricle integration tests."""

from __future__ import annotations

from typing import TYPE_CHECKING, Any

if TYPE_CHECKING:
    from .ascii_trace import (
        AsciiTraceParser,
        EventPredicate,
        PacketChunk,
        TraceContext,
        TraceEvent,
        TraceEventType,
        TraceLog,
        TraceParser,
    )
    from .async_executor import AsyncExector
    from .layout import FilesystemLayout, ProgramIOLayout

__all__ = [
    'AsciiTraceParser',
    'AsyncExector',
    'EventPredicate',
    'FilesystemLayout',
    'PacketChunk',
    'ProgramIOLayout',
    'TraceContext',
    'TraceEvent',
    'TraceEventType',
    'TraceLog',
    'TraceParser',
]


def __getattr__(name: str) -> Any:
    if name in {
        'AsciiTraceParser',
        'EventPredicate',
        'PacketChunk',
        'TraceContext',
        'TraceEvent',
        'TraceEventType',
        'TraceLog',
        'TraceParser',
    }:
        from . import ascii_trace

        return getattr(ascii_trace, name)
    if name == 'AsyncExector':
        from .async_executor import AsyncExector

        return AsyncExector
    if name in {'FilesystemLayout', 'ProgramIOLayout'}:
        from . import layout

        return getattr(layout, name)
    raise AttributeError(f'module {__name__!r} has no attribute {name!r}')
