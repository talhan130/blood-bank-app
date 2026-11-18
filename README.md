# Blood Bank App (DSA Project)

C++ backend (REST API) + React frontend. Frontend backend se `fetch()` ke zariye API calls karta hai.

```
React (localhost:5173)  --HTTP/JSON-->  C++ server (localhost:8080/api)
```

## Run karne ka tareeqa

**Terminal 1 - Backend** (g++ with C++17 chahiye)

Windows (MinGW g++): `cd backend` phir `build.bat` double-click ya chalayein.
Linux / Mac:
```
cd backend
make run
```
Server chalne par `Blood Bank API running on http://localhost:8080` likha aayega. Is terminal ko band mat karein.

**Terminal 2 - Frontend** (Node.js 18+ chahiye)
```
cd frontend
npm install
npm run dev
```
Browser mein kholo: http://localhost:5173

Backend ka port badalna ho: `PORT=9000 ./bloodbank`, aur frontend mein `.env.example` ko `.env` bana kar `VITE_API_URL` set karo.
Data `backend/data.json` mein save hota hai (pehli dafa demo data khud ban jata hai).

## DSA kahan use hui

| Data structure | File | Kis kaam ke liye |
|---|---|---|
| Hash Table (chaining + rehash) | `DonorHashTable.h` | Donors ko id se O(1) mein dhoondna |
| Binary Search Tree | `BloodInventoryBST.h` | Blood units expiry date ke order mein, purana khoon pehle use |
| Max-Heap (Priority Queue) | `RequestHeap.h` | Sab se urgent request hamesha top par |
| Singly Linked List | `HistoryList.h` | Fulfilled / cancelled requests ki history (newest first) |
| Merge Sort | `Sorting.h` | Donors ko name / age / blood group se sort karna |

`BloodBank.h` mein saari logic hai (blood group compatibility, 90-din donation rule, validation, save/load). `main.cpp` sirf routes hain.

## API endpoints

| Method | URL | Kaam |
|---|---|---|
| GET | `/api/stats` | Dashboard ke numbers |
| GET / POST | `/api/donors` | List (`?group=&city=&sort=name\|age\|bloodGroup`) / add |
| GET / PUT / DELETE | `/api/donors/:id` | Ek donor |
| GET | `/api/compatible-donors?group=A%2B` | Compatible eligible donors |
| GET / POST | `/api/inventory` | Blood units (expiry order) / add |
| GET | `/api/inventory/summary` | Group-wise stock |
| POST | `/api/inventory/remove-expired` | Expired units hatao |
| DELETE | `/api/inventory/:id` | Ek unit hatao |
| GET / POST | `/api/requests` | Pending requests (priority order) / add |
| POST | `/api/requests/fulfill-next` | Sab se urgent fulfillable request poori karo |
| DELETE | `/api/requests/:id` | Request cancel |
| GET | `/api/history` | Purani requests |

## Folder structure
```
backend/   include/*.h (DSA + logic), src/main.cpp (API), Makefile
frontend/  src/api.js (saari API calls), src/components/* (pages)
```
