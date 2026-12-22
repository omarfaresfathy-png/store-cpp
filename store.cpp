// Simple console store (catalog, cart, checkout)
// Build: g++ -std=c++17 -Wall -Wextra -o store store.cpp
#include <climits>
#include <cstddef>
#include <exception>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

// Change this one line to switch currency (e.g. "EGP ")
constexpr const char* kCurrency = "$";

struct Product {
    int id;
    std::string name;
    long long priceCents;  // money is stored in cents to avoid floating point errors
    int stock;
};

// The cart stores only the product id; name, price and stock are always read
// from the catalog, so the cart can never hold stale data.
struct CartItem {
    int productId;
    int quantity;
};

std::string formatMoney(long long cents) {
    std::ostringstream os;
    os << kCurrency << cents / 100 << '.' << std::setw(2) << std::setfill('0') << cents % 100;
    return os.str();
}

enum class ReadStatus { Ok, Invalid, Eof };

// Reads a whole line and accepts it only if it is exactly one integer
// (so "2abc" or "2 5" are rejected instead of leaving junk in the input buffer).
ReadStatus readInt(const std::string& prompt, int& value) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        return ReadStatus::Eof;  // input closed (Ctrl+D / Ctrl+Z / end of piped input)
    }
    try {
        std::size_t pos = 0;
        long long parsed = std::stoll(line, &pos);
        if (line.find_first_not_of(" \t\r", pos) != std::string::npos) return ReadStatus::Invalid;
        if (parsed < INT_MIN || parsed > INT_MAX) return ReadStatus::Invalid;
        value = static_cast<int>(parsed);
        return ReadStatus::Ok;
    } catch (const std::exception&) {
        return ReadStatus::Invalid;
    }
}

class Store {
public:
    Store()
        : products_{
              {1, "T-Shirt", 25000, 10},
              {2, "Jeans", 50000, 5},
              {3, "Hoodie", 75000, 8},
              {4, "Sneakers", 120000, 3},
              {5, "Cap", 15000, 15},
          } {}

    void run() {
        while (true) {
            std::cout << "\n--- Welcome to Advanced Brand Store ---\n"
                      << "1. View Catalog\n"
                      << "2. Add Item to Cart\n"
                      << "3. View Shopping Cart\n"
                      << "4. Remove Item from Cart\n"
                      << "5. Checkout\n"
                      << "6. Exit Store\n";

            int choice = 0;
            ReadStatus status = readInt("Enter your choice: ", choice);
            if (status == ReadStatus::Eof) {
                std::cout << "\nInput closed. Goodbye!\n";
                return;
            }
            if (status == ReadStatus::Invalid) {
                std::cout << "[ERROR] Invalid input! Please enter a valid number.\n";
                continue;
            }

            switch (choice) {
                case 1:
                    showProducts();
                    break;
                case 2:
                    handleAdd();
                    break;
                case 3:
                    showCart();
                    break;
                case 4:
                    handleRemove();
                    break;
                case 5:
                    checkout();
                    break;
                case 6:
                    std::cout << "Goodbye! Thank you for visiting.\n";
                    return;
                default:
                    std::cout << "[WARNING] Invalid selection. Please try again.\n";
            }
        }
    }

private:
    std::vector<Product> products_;
    std::vector<CartItem> cart_;

    Product* findProduct(int id) {
        for (auto& p : products_) {
            if (p.id == id) return &p;
        }
        return nullptr;
    }

    const Product* findProduct(int id) const {
        for (const auto& p : products_) {
            if (p.id == id) return &p;
        }
        return nullptr;
    }

    CartItem* findCartItem(int productId) {
        for (auto& item : cart_) {
            if (item.productId == productId) return &item;
        }
        return nullptr;
    }

    long long cartTotal() const {
        long long total = 0;
        for (const auto& item : cart_) {
            if (const Product* p = findProduct(item.productId)) {
                total += p->priceCents * item.quantity;
            }
        }
        return total;
    }

    // ---- input handlers ----
    // Returns false if input was invalid or closed; the caller just goes back to the menu.
    void handleAdd() {
        int id = 0, qty = 0;
        if (readInt("Enter Product ID: ", id) != ReadStatus::Ok ||
            readInt("Enter Quantity: ", qty) != ReadStatus::Ok) {
            std::cout << "[ERROR] Invalid input! Please enter a valid number.\n";
            return;
        }
        addToCart(id, qty);
    }

    void handleRemove() {
        int id = 0;
        if (readInt("Enter Product ID to remove: ", id) != ReadStatus::Ok) {
            std::cout << "[ERROR] Invalid input! Please enter a valid number.\n";
            return;
        }
        removeFromCart(id);
    }

    // ---- store logic ----
    void showProducts() const {
        std::cout << "\n=============================================\n"
                  << "              AVAILABLE PRODUCTS\n"
                  << "=============================================\n"
                  << std::left << std::setw(6) << "ID" << std::setw(18) << "Name"
                  << std::setw(12) << "Price" << "Stock\n"
                  << "---------------------------------------------\n";

        for (const auto& p : products_) {
            std::cout << std::left << std::setw(6) << p.id << std::setw(18) << p.name
                      << std::setw(12) << formatMoney(p.priceCents)
                      << (p.stock > 0 ? std::to_string(p.stock) : "OUT OF STOCK") << '\n';
        }
        std::cout << "=============================================\n";
    }

    void addToCart(int productId, int quantity) {
        if (quantity <= 0) {
            std::cout << "[WARNING] Quantity must be greater than 0!\n";
            return;
        }

        Product* product = findProduct(productId);
        if (!product) {
            std::cout << "[ERROR] Product ID not found!\n";
            return;
        }
        if (product->stock == 0) {
            std::cout << "[ERROR] Sorry, " << product->name << " is out of stock.\n";
            return;
        }

        CartItem* existing = findCartItem(productId);
        int inCart = existing ? existing->quantity : 0;

        // Compare with subtraction so the check can never overflow
        if (quantity > product->stock - inCart) {
            std::cout << "[ERROR] Cannot add " << quantity << ". Only " << product->stock
                      << " units of " << product->name << " are available";
            if (inCart > 0) std::cout << " (" << inCart << " already in your cart)";
            std::cout << ".\n";
            return;
        }

        if (existing) {
            existing->quantity += quantity;
            std::cout << "[OK] Updated " << product->name << " quantity in cart to "
                      << existing->quantity << ".\n";
        } else {
            cart_.push_back({productId, quantity});
            std::cout << "[OK] Added " << quantity << " x " << product->name << " to your cart.\n";
        }
    }

    void removeFromCart(int productId) {
        for (auto it = cart_.begin(); it != cart_.end(); ++it) {
            if (it->productId == productId) {
                cart_.erase(it);
                std::cout << "[OK] Item removed from your cart.\n";
                return;
            }
        }
        std::cout << "[ERROR] That product is not in your cart.\n";
    }

    void showCart() const {
        if (cart_.empty()) {
            std::cout << "\nYour cart is currently empty.\n";
            return;
        }

        std::cout << "\n=============================================\n"
                  << "                 YOUR CART\n"
                  << "=============================================\n"
                  << std::left << std::setw(6) << "ID" << std::setw(18) << "Name"
                  << std::setw(10) << "Qty" << "Subtotal\n"
                  << "---------------------------------------------\n";

        for (const auto& item : cart_) {
            const Product* p = findProduct(item.productId);
            if (!p) continue;
            std::cout << std::left << std::setw(6) << p->id << std::setw(18) << p->name
                      << std::setw(10) << item.quantity
                      << formatMoney(p->priceCents * item.quantity) << '\n';
        }

        std::cout << "---------------------------------------------\n"
                  << "TOTAL AMOUNT: " << formatMoney(cartTotal()) << '\n'
                  << "=============================================\n";
    }

    void checkout() {
        if (cart_.empty()) {
            std::cout << "[ERROR] Your cart is empty. Nothing to checkout.\n";
            return;
        }

        // Validate everything first, so we never end up with a half-applied order
        for (const auto& item : cart_) {
            const Product* p = findProduct(item.productId);
            if (!p || p->stock < item.quantity) {
                std::cout << "[ERROR] Stock changed, please review your cart.\n";
                return;
            }
        }

        showCart();
        std::cout << "Processing payment and updating inventory...\n";

        for (const auto& item : cart_) {
            findProduct(item.productId)->stock -= item.quantity;
        }
        cart_.clear();
        std::cout << "Transaction successful! Thank you for shopping with us.\n";
    }
};

}  // namespace

int main() {
    Store store;
    store.run();
    return 0;
}
