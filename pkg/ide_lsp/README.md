# ide_lsp

Talks to a language server over its input and output, as the
[Language Server Protocol](https://microsoft.github.io/language-server-protocol/) says.

- `Frames` cuts what the server writes into messages, and `frame` wraps one for sending.
- `initialize`, `did_open`, `hover` and the others write a message. `Event.read` reads one.
- `uri_of` and `path_of` turn paths into `file:` addresses and back, also those of Windows.
- `serve` runs one server at a time on a thread of its own. It stops one politely, and ends it when it does not answer.
- `serve_all` runs several side by side, one in each lane. One that hangs or ends does not touch the others.
- `reply` answers what a server asks, and `problems_of` asks the ones that tell problems only then.
- `complete` asks what fits at a place, which gives `Event.Items`, and `choose` asks what else one of them changes.

Lines and characters count from 0. Characters are bytes when `Event.Ready` says `utf8`, and otherwise UTF-16 units.
