# Local HTTP API

The server listens on `127.0.0.1` port `18765`. Both clients use HTTP/1.1 with a fresh connection per call. The shared implementation is in [Http.cpp](../shared/Http.cpp).

Send `Host: 127.0.0.1:18765` and `X-Blood-Bank: 1`. This header identifies an app request and is not authentication. The server rejects browser Origin headers and chunked bodies. Use Content-Length for a nonempty body.

Each request body is one tab-separated row of printable ASCII fields, without a trailing newline. Replies have one row per line. The column names below describe the order. No headings are sent. An empty list produces an empty body. Supply group names such as `A+` literally.

| Method | Path | Input | Result |
| --- | --- | --- | --- |
| GET | `/api/health` | None | BloodBank/1 |
| GET | `/api/overview` | None | Summary, stock rows and optional last receipt |
| GET | `/api/donors` | None | All donors |
| GET | `/api/donors/{id}` | None | One donor |
| POST | `/api/donors/search` | term, group or All, order | Matching donors |
| POST | `/api/donors` | name, group, phone, centre | New donor |
| PUT | `/api/donors/{id}` | name, group, phone, centre | Updated donor |
| DELETE | `/api/donors/{id}` | None | Removal confirmation |
| POST | `/api/donors/{id}/donate` | None | Adds one unit of the donor's group |
| POST | `/api/stock` | group, units (1 to 999) | Receipt confirmation |
| POST | `/api/stock/undo` | group, units of latest receipt | Removes that receipt |
| GET | `/api/requests` | None | Waiting cases, first to last |
| POST | `/api/requests` | case label, group, units (1 to 20), centre | New case |
| POST | `/api/requests/{id}/fill` | None | Fills the first case if all units are available |
| DELETE | `/api/requests/{id}` | None | Cancels the first case without changing stock |
| GET | `/api/history` | None | Local time, event, details |
| POST | `/api/route` | from, to | Shortest path, then connected centres in visit order |
| POST | `/api/sample` | None | Adds fictional examples to a fresh database |

A donor row contains ID, name, group, phone and centre. A request row contains ID, case label, group, units and centre. Sort orders are ID, Name, Group and Centre. Valid groups and centres are listed in [Types.h](../shared/Types.h).

The first overview row contains donor count, stock total, waiting count, requested units and the highest-stock group. The next eight rows each contain group, group stock and the combined positive/negative subtotal for its type. The optional final row gives the group and quantity of the most recent undoable receipt.

## Try a read-only request

With the server running, enter this in PowerShell.

```powershell
curl.exe -H "X-Blood-Bank: 1" http://127.0.0.1:18765/api/overview
```

A successful request returns 200 or 201. Errors return one message with 400 for invalid input, 403 for a missing app header or incorrect host, 404 for an unknown record or endpoint, 409 for a conflict and 500 for a failed save. A failed stock check leaves the request in the queue.
