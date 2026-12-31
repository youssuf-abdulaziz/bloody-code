# ide_lsp

Talks to a language server over its input and output, as the
[Language Server Protocol](https://microsoft.github.io/language-server-protocol/) says.

- `Frames` cuts what the server writes into messages, and `frame` wraps one for sending.
- `initialize`, `did_open`, `hover` and the others write a message. `Event.read` reads one.
- `uri_of` and `path_of` turn paths into `file:` addresses and back, also those of Windows.
- `serve` runs servers on a thread of its own. It stops one politely, and ends it when it does not answer.

Lines and characters count from 0. Characters are bytes when `Event.Ready` says `utf8`, and otherwise UTF-16 units.
