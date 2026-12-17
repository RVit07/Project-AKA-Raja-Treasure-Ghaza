#include <iostream>
#include <fstream>
#include <vector>
#include <string>

std::vector<std::string> parseCsvLine(const std::string& line) {
    std::vector<std::string> result;
    std::string field;
    bool inQuotes = false;

    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '"') {
            if (inQuotes && i + 1 < line.size() && line[i + 1] == '"') {
                field += '"';
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (c == ',' && !inQuotes) {
            result.push_back(field);
            field.clear();
        } else if (c != '\r' && c != '\n') {
            field += c;
        }
    }
    result.push_back(field);
    return result;
}

std::string sanitizeText(const std::string& text) {
    std::string clean;
    for (char c : text) {
        if (c == '|' || c == '\n' || c == '\r' || c == '\t') {
            clean += ' ';
        } else {
            clean += c;
        }
    }
    return clean;
}

int main() {
    std::ifstream input("amazon_products.csv");
    if (!input.is_open()) {
        std::cerr << "Gagal membuka amazon_products.csv. Pastikan file berada di folder yang sama.\n";
        return 1;
    }

    std::ofstream output("products_clean.txt");
    std::string line;
    std::getline(input, line);

    int savedCount = 0;
    const int MAX_ROWS = 30000;
    while (std::getline(input, line) && savedCount < MAX_ROWS) {
        std::vector<std::string> cols = parseCsvLine(line);
        if (cols.size() < 7) continue;

        try {
            std::string title = sanitizeText(cols[1]);
            double stars = std::stod(cols[4]);
            int reviews = std::stoi(cols[5]);
            double price = std::stod(cols[6]);

            if (!title.empty() && price > 0.0 && stars > 0.0) {
                output << title << "|" << price << "|" << stars << "|" << reviews << "\n";
                ++savedCount;
            }
        } catch (...) {
            continue;
        }
    }
    std::cout << "Selesai! Berhasil mengekstrak " << savedCount << " produk ke products_clean.txt\n";
    return 0;
}