<div align="center">

# AutoPart

**A parts counter for Windows, driven from the keyboard. Built with C++ and Qt.**

[![C++20](https://img.shields.io/badge/C%2B%2B-20-7552FF?logo=cplusplus&logoColor=white&labelColor=131219)](CMakeLists.txt)
[![Qt 6](https://img.shields.io/badge/Qt-6-7552FF?logo=qt&logoColor=white&labelColor=131219)](https://www.qt.io)
[![SQLite](https://img.shields.io/badge/data-SQLite-7552FF?logo=sqlite&logoColor=white&labelColor=131219)](third_party/sqlite)
[![Windows](https://img.shields.io/badge/runs%20on-Windows-7552FF?labelColor=131219)](#quick-start)

[Features](#features) · [Quick start](#quick-start) · [Shortcuts](#shortcuts) · [Options](#options) · [Architecture](#architecture)

</div>

---

AutoPart is what the person behind a parts counter works in all day: sell parts, take payment, print the invoice, book in stock and chase accounts. Every screen has its own function key, so a sale never needs the mouse.

<img src=".github/point-of-sale.png" alt="A sale with two brake pad lines, their pricing, and stock at each branch" width="100%">

## Features

- **Point of sale**: add parts by number or search, change price and discount on the line, and split payment across methods
- **Quotes and suspended sales**: save a sale, then pick it up later
- **Stock by branch**: see what every branch holds while you sell, and each part's movements on its bin card
- **Orders**: buy from suppliers or other branches, and book in deliveries line by line as they arrive
- **Credit notes**: return parts against the invoice they were sold on
- **Accounts**: credit limits, payments and a full ledger for each customer
- **Operators**: everyone signs in with their own code and PIN

<img src=".github/main-menu.png" alt="The main menu, with a function key for each screen and the latest documents" width="100%">

## Quick start

You need Visual Studio with the C++ desktop workload, and [Qt 6.5](https://www.qt.io/download-open-source) or later for MSVC.

```powershell
.\build.ps1 -Qt C:\Qt\6.8.3\msvc2022_64
.\build\autopart.exe
```

Sign in as `SD7847` with PIN `1234`.

The first start fills a demo database with about 5,000 parts, 3,000 customers and a season of invoices across four branches. All of it is made up, and card and pay-by-link payments are simulated.

## Shortcuts

`F1` to `F10` open the screens on the main menu. Right-click one to change what its key opens.

| Key | What it does |
| --- | --- |
| `Ctrl B` | Change branch |
| `Ctrl L` | Log out |

During a sale:

| Key | What it does |
| --- | --- |
| `F2` | Take payment |
| `F3` | Remove the line |
| `F5` | Search for a part |
| `F6` | Order the part |
| `F7` | Open the full product |
| `F8` / `F9` | Save as a quote / suspend |
| `F11` / `F12` | Previous step / next step |
| `Alt 1` to `Alt 9` | Open an entry in the side panel |

## Options

| Option | Description |
| --- | --- |
| `--db <file>` | Database to open. The usual one is `%LOCALAPPDATA%\AutoPartCpp\autopart-demo.db` |
| `--empty` | Start a new database without the demo records |
| `--branch <code>` | Branch to trade at, such as `BR02`. Otherwise the last one used on this computer |
| `--scale <number>` | Make everything larger or smaller, such as `1.25` |

## Architecture

```
src/sales                 prices, tax, credits and orders, with no database or screen
src/storage               reads and writes the store's records, one file per subject
src/storage/database      SQLite connection, statements and transactions
src/storage/demo          builds the made-up company
src/app/shell             sign in, main menu, title bar contents, accounts
src/app/point_of_sale     the four steps of a sale, and taking payment
src/app/documents         invoices, credit notes, preview and printing
src/app/orders            order book, new orders, booking in
src/app/inquiries         account ledger and bin card
src/app/maintenance       customers, products, suppliers, stock adjustments
src/app/pickers           search windows for choosing a record
src/app/style             buttons, tables, forms and other pieces every screen uses
```

## Credits

[SQLite](https://www.sqlite.org) is in the public domain, and its source is included. Qt is used under the [LGPL](https://doc.qt.io/qt-6/lgpl.html).
