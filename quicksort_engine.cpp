#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <stack>
#include <chrono>
#include <algorithm>
#include <random>
#include <iomanip>
#include <utility>

struct Product {
    std::string title;
    double price;
    double rating;
    int reviews;
};

std::string escapeJson(const std::string& s) {
    std::string out;
    for (unsigned char c : s) {
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\b') out += "\\b";
        else if (c == '\f') out += "\\f";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (c >= 0x20) out += static_cast<char>(c);
    }
    return out;
}

bool compareProducts(const Product& a, const Product& b, const std::string& sortBy, bool ascending) {
    double valA = (sortBy == "rating") ? a.rating : a.price;
    double valB = (sortBy == "rating") ? b.rating : b.price;
    if (valA == valB) {
        return ascending ? (a.reviews < b.reviews) : (a.reviews > b.reviews);
    }
    return ascending ? (valA < valB) : (valA > valB);
}

int partition(std::vector<Product>& arr, int low, int high, const std::string& sortBy, bool ascending) {
    Product pivot = arr[high];
    int i = low - 1;

    for (int j = low; j < high; ++j) {
        if (compareProducts(arr[j], pivot, sortBy, ascending)) {
            ++i;
            std::swap(arr[i], arr[j]);
        }
    }
    std::swap(arr[i + 1], arr[high]);
    return i + 1;
}

void quickSortIterative(std::vector<Product>& arr, const std::string& sortBy, bool ascending) {
    int n = static_cast<int>(arr.size());
    if (n <= 1) return;

    std::stack<std::pair<int, int>> st;
    st.push({0, n - 1});

    while (!st.empty()) {
        std::pair<int, int> range = st.top();
        st.pop();

        int low = range.first;
        int high = range.second;

        if (low < high) {
            int p = partition(arr, low, high, sortBy, ascending);
            if (p - 1 > low) {
                st.push({low, p - 1});
            }
            if (p + 1 < high) {
                st.push({p + 1, high});
            }
        }
    }
}

void quickSortRecursive(std::vector<Product>& arr, int low, int high, int depth, bool& overflow, const std::string& sortBy, bool ascending) {
    if (overflow || low >= high) return;
    if (depth > 18000) {
        overflow = true;
        return;
    }

    int p = partition(arr, low, high, sortBy, ascending);
    quickSortRecursive(arr, low, p - 1, depth + 1, overflow, sortBy, ascending);
    quickSortRecursive(arr, p + 1, high, depth + 1, overflow, sortBy, ascending);
}

std::vector<Product> loadDataset(int needed, std::string& sourceName) {
    std::vector<Product> data;
    std::ifstream file("products_clean.txt");

    if (file.is_open()) {
        sourceName = "products_clean.txt (Amazon Kaggle Dataset)";
        std::string line;
        while (std::getline(file, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            std::stringstream ss(line);
            std::string title, priceStr, ratingStr, reviewsStr;

            if (std::getline(ss, title, '|') &&
                std::getline(ss, priceStr, '|') &&
                std::getline(ss, ratingStr, '|') &&
                std::getline(ss, reviewsStr, '|')) {
                try {
                    Product p;
                    p.title = title;
                    p.price = std::stod(priceStr);
                    p.rating = std::stod(ratingStr);
                    p.reviews = std::stoi(reviewsStr);
                    data.push_back(p);
                } catch (...) {
                    continue;
                }
            }
        }
    }

    if (data.empty()) {
        sourceName = "Fallback Sample Data (Jalankan prepare_data.exe untuk CSV asli)";
        std::mt19937 gen(1080725);
        std::uniform_real_distribution<double> priceDist(5.0, 500.0);
        std::uniform_real_distribution<double> ratingDist(1.0, 5.0);
        std::uniform_int_distribution<int> revDist(1, 15000);

        int count = std::max(needed, 10000);
        for (int i = 1; i <= count; ++i) {
            Product p;
            p.title = "Amazon Sample Product #" + std::to_string(i);
            p.price = std::round(priceDist(gen) * 100.0) / 100.0;
            p.rating = std::round(ratingDist(gen) * 10.0) / 10.0;
            p.reviews = revDist(gen);
            data.push_back(p);
        }
    }

    while (static_cast<int>(data.size()) < needed) {
        size_t currentSize = data.size();
        for (size_t i = 0; i < currentSize && static_cast<int>(data.size()) < needed; ++i) {
            data.push_back(data[i]);
        }
    }

    return data;
}

std::vector<Product> prepareScenario(const std::vector<Product>& baseData, int n, const std::string& condition, const std::string& sortBy, bool ascending) {
    std::vector<Product> subset(baseData.begin(), baseData.begin() + n);
    std::mt19937 gen(42);

    if (condition == "random") {
        std::shuffle(subset.begin(), subset.end(), gen);
    } else if (condition == "sorted") {
        std::sort(subset.begin(), subset.end(), [&](const Product& a, const Product& b) {
            return compareProducts(a, b, sortBy, ascending);
        });
    } else if (condition == "nearly_sorted") {
        std::sort(subset.begin(), subset.end(), [&](const Product& a, const Product& b) {
            return compareProducts(a, b, sortBy, ascending);
        });
        int swaps = std::max(1, n / 20);
        std::uniform_int_distribution<int> dist(0, n - 1);
        for (int i = 0; i < swaps; ++i) {
            std::swap(subset[dist(gen)], subset[dist(gen)]);
        }
    }
    return subset;
}

std::vector<int> parseSizes(const std::string& raw) {
    std::vector<int> sizes;
    std::stringstream ss(raw);
    std::string token;
    while (std::getline(ss, token, ',')) {
        try {
            int val = std::stoi(token);
            if (val > 0 && val <= 100000) {
                sizes.push_back(val);
            }
        } catch (...) {
            continue;
        }
    }
    if (sizes.empty()) {
        sizes = {10, 100, 500, 1000, 2500, 5000, 10000};
    }
    return sizes;
}

int main(int argc, char* argv[]) {
    std::string mode = (argc > 1) ? argv[1] : "both";
    std::string sortBy = (argc > 2) ? argv[2] : "price";
    std::string order = (argc > 3) ? argv[3] : "asc";
    std::string condition = (argc > 4) ? argv[4] : "random";
    std::string sizesArg = (argc > 5) ? argv[5] : "10,100,500,1000,2500,5000,10000";

    bool ascending = (order != "desc");
    std::vector<int> sizes = parseSizes(sizesArg);

    int maxN = *std::max_element(sizes.begin(), sizes.end());
    std::string sourceName;
    std::vector<Product> baseData = loadDataset(maxN, sourceName);

    std::vector<Product> lastSortedPreview;

    std::cout << std::fixed << std::setprecision(4);
    std::cout << "{\n";
    std::cout << "  \"source\": \"" << escapeJson(sourceName) << "\",\n";
    std::cout << "  \"results\": [\n";

    for (size_t i = 0; i < sizes.size(); ++i) {
        int n = sizes[i];
        std::vector<Product> scenarioData = prepareScenario(baseData, n, condition, sortBy, ascending);

        double iterMs = -1.0;
        double recMs = -1.0;
        bool recOverflow = false;

        if (mode == "both" || mode == "iterative") {
            std::vector<Product> arrIter = scenarioData;
            auto start = std::chrono::high_resolution_clock::now();
            quickSortIterative(arrIter, sortBy, ascending);
            auto end = std::chrono::high_resolution_clock::now();
            iterMs = std::chrono::duration<double, std::milli>(end - start).count();

            if (i == sizes.size() - 1) {
                lastSortedPreview = arrIter;
            }
        }

        if (mode == "both" || mode == "recursive") {
            std::vector<Product> arrRec = scenarioData;
            auto start = std::chrono::high_resolution_clock::now();
            quickSortRecursive(arrRec, 0, n - 1, 0, recOverflow, sortBy, ascending);
            auto end = std::chrono::high_resolution_clock::now();
            if (!recOverflow) {
                recMs = std::chrono::duration<double, std::milli>(end - start).count();
                if (lastSortedPreview.empty() && i == sizes.size() - 1) {
                    lastSortedPreview = arrRec;
                }
            }
        }

        std::cout << "    {\"n\": " << n
                  << ", \"iterative_ms\": " << iterMs
                  << ", \"recursive_ms\": " << recMs
                  << ", \"rec_overflow\": " << (recOverflow ? "true" : "false") << "}";
        if (i + 1 < sizes.size()) std::cout << ",";
        std::cout << "\n";
    }

    std::cout << "  ],\n";
    std::cout << "  \"preview\": [\n";

    int previewLimit = std::min(15, static_cast<int>(lastSortedPreview.size()));
    for (int i = 0; i < previewLimit; ++i) {
        const Product& p = lastSortedPreview[i];
        std::cout << "    {\"title\": \"" << escapeJson(p.title) << "\""
                  << ", \"price\": " << p.price
                  << ", \"rating\": " << p.rating
                  << ", \"reviews\": " << p.reviews << "}";
        if (i + 1 < previewLimit) std::cout << ",";
        std::cout << "\n";
    }

    std::cout << "  ]\n";
    std::cout << "}\n";

    return 0;
}