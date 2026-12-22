# Blood Bank

A C++17 desktop application for practising donor registration, blood stock tracking and request handling. The Windows interface and the terminal client both talk to a separate C++ server over HTTP. Everything runs on one computer.

![Dashboard preview with six fictional donors, stock by group and three pending cases](docs/overview.png)

*Layout preview using the built-in sample records. Windows draws the controls with the system font.*

## Run on Windows 10 or 11

**[BloodBank-Windows-x64.zip](https://github.com/talhan130/blood-bank-app/raw/refs/heads/main/downloads/BloodBank-Windows-x64.zip)** · [View the ZIP on GitHub](downloads/BloodBank-Windows-x64.zip)

Extract the entire ZIP to a writable folder. Keep **BloodBank.exe** and **BloodBankServer.exe** together. Double-click **BloodBank.exe**. It starts the server and closes it when the window exits.

The package contains an unsigned 64-bit Windows build. The API and application logic passed tests on Linux. Native Windows startup remains unverified.

To build from source, open PowerShell in the repository folder with a current MinGW-w64 C++17 compiler on your PATH. Run each command on one line.

```powershell
g++ -std=c++17 -O2 -static backend/Server.cpp backend/Bank.cpp backend/Directory.cpp backend/Routes.cpp backend/Storage.cpp shared/Http.cpp -o BloodBankServer.exe -lws2_32
g++ -std=c++17 -O2 -static frontend/Desktop.cpp frontend/View.cpp frontend/Actions.cpp shared/Http.cpp -o BloodBank.exe -mwindows -lgdi32 -luser32 -lmsimg32 -lws2_32
.\BloodBank.exe
```

To show the two processes separately, start `BloodBankServer.exe` from a terminal. In another terminal, run `.\BloodBank.exe --connect`. Close a manually started server with Ctrl+C. Only one server can listen on the local port at a time.

## Try a short demo

1. On a fresh database choose **Load sample**. The overview shows six fictional donors, 66 units and three requests.
2. Open **Donors → Search / sort**. Try `#3`, then clear the search and order the directory by name. Use **Donate** on a donor to add one unit of their group.
3. In **Requests**, fill Case A and Case B. Case C needs three AB- units. If only two are in stock, it stays at the front of the queue.
4. Open **Blood stock → Receive stock** and add one AB- unit. Return to **Requests** and fill Case C. Check the deduction in **Activity**.
5. In **Centre routes** choose Clifton and Malir. The shortest path in the example network goes through Saddar and Gulshan.
6. Close and reopen the app. Your changes should still be there.

Use **Tab** to move between form fields, **Enter** to submit, **Esc** to cancel, and **F5** to refresh a page. The demo can be loaded only into a new database.

## How the code fits together

| File | Responsibility |
| --- | --- |
| [Desktop.cpp](frontend/Desktop.cpp), [View.cpp](frontend/View.cpp) | Window, controls, drawing and mouse input |
| [Actions.cpp](frontend/Actions.cpp) | Turns button presses into API calls and refreshes the view |
| [Console.cpp](frontend/Console.cpp) | Alternative terminal interface |
| [Http.cpp](shared/Http.cpp) | Client and server sockets, local HTTP messages |
| [Server.cpp](backend/Server.cpp) | Accepts one request at a time and saves successful changes |
| [Bank.cpp](backend/Bank.cpp) | Donors, stock receipts, donations, queue and recent activity |
| [Directory.cpp](backend/Directory.cpp) | Search, sorting and stock totals |
| [Routes.cpp](backend/Routes.cpp) | Paths between the seven example centres |
| [Storage.cpp](backend/Storage.cpp) | File validation, save and reload |

The directory keeps IDs in increasing order. A search for `#7` halves the remaining range on each step. Text searches scan for a matching substring. Sorting swaps neighbouring rows in a copy, so a name sort never changes the ID order. Removing a donor shifts the following records left.

A circular queue serves requests in arrival order. A stack lets you undo the latest manual stock receipts until a request is filled. Donations stay separate. The stock summary combines positive and negative counts in a binary tree and adds the subtotals recursively. A linked list holds the latest 500 activity entries.

The map uses two-way connections. Breadth-first search finds the route with the fewest links. Depth-first search lists connected centres in visiting order. These links are examples for the project, not measured roads or travel times.

## Data and limits

Use fictional records only. This classroom simulation has no medical eligibility checks, crossmatching, expiry management, user accounts or encryption. It deducts units only from the exact group requested. The API is intended for a single user on a trusted computer. Keep it local.

- The server saves plain text to `blood-bank.db` in its working folder. The desktop launcher uses the folder containing both executables. Close the app before copying that file for a backup. To start fresh, move the file to a safe location while the server is closed.
- Maximums are 500 donors, 100 waiting requests, 9,999 units per group, 50 undoable manual receipts and 500 activity entries.
- Use English text up to 32 characters for names or case labels. A phone number must be unique and contain 7 to 15 digits. Removing a donor leaves earlier activity in the log.
- The app uses its own file format. Previous web or console databases are not imported.

## Terminal version on Linux

From the project root, compile both programs and run the server.

```sh
g++ -std=c++17 -O2 backend/*.cpp shared/Http.cpp -o BloodBankServer
g++ -std=c++17 -O2 frontend/Console.cpp shared/Http.cpp -o BloodBankConsole
./BloodBankServer
```

Run `./BloodBankConsole` in a second terminal. On Windows, compile the console client with `-lws2_32` at the end of the command and run it alongside the server.

## Verification

Build and run the offline checks from the repository root.

```sh
g++ -std=c++17 tests/Checks.cpp backend/Bank.cpp backend/Directory.cpp backend/Routes.cpp backend/Storage.cpp shared/Http.cpp -o Checks
./Checks
```

On Windows append `-lws2_32` and use `.\Checks.exe`. For the live HTTP tests, close any running copy first and start the server in a **new empty test directory**. Run `./Checks --api` from the repository root. The live checks create fictional records in the server's working directory.

See the [API reference](docs/API.md) for the request and response fields.
