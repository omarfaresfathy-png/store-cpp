[Uploading store-cpp-README.md…]()
# Console Store (C++)

A clothing store in the console: catalog, cart, and checkout.
Written in **C++17** with no external libraries.

## Features

- **Money in cents** (`long long priceCents`) instead of `float`, so there's no rounding error in the arithmetic.
- **The cart stores only IDs**: name, price and stock are always read from the catalog, so the cart can never hold stale data.
- **Strict number parsing**: the input has to be a complete integer, so `2abc` or `2 5` are rejected instead of leaving leftovers in the input buffer.
- **End of input is handled** (`Ctrl+D` / `Ctrl+Z` / input piped from a file) without hanging.
- Stock is checked both when adding to the cart and at checkout.

## Build and run

```bash
g++ -std=c++17 -Wall -Wextra -o store store.cpp
./store
```

On Windows:

```powershell
g++ -std=c++17 -Wall -Wextra -o store.exe store.cpp
.\store.exe
```

Want a different currency? Change one line at the top of the file:

```cpp
constexpr const char* kCurrency = "$";
```

## Structure

```
store-cpp/
└── store.cpp
```
