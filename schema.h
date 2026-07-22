#pragma once
#include "config.h"
#include <string>
#include <vector>
#include <cstdint>
#include <sstream>

// A single field value (tagged union style using a variant-like approach for C++14)
struct FieldValue {
    DataType type;
    std::string str_val;
    int32_t int_val = 0;

    std::string to_string() const {
        if (type == DataType::String) return str_val;
        return std::to_string(int_val);
    }
};

// A record is a vector of field values matching the schema column order
struct Record {
    std::vector<FieldValue> fields;

    // Compute a deterministic hash key from the first column (primary key)
    std::string key() const {
        if (fields.empty()) return "";
        return fields[0].to_string();
    }
};

// Serialize a record to a pipe-delimited line
inline std::string serialize_record(const Record& rec) {
    std::string line;
    for (size_t i = 0; i < rec.fields.size(); ++i) {
        if (i > 0) line += '|';
        line += rec.fields[i].to_string();
    }
    return line;
}

// Deserialize a pipe-delimited line into a record given the schema
inline Record deserialize_record(const std::string& line, const std::vector<ColumnDef>& columns) {
    Record rec;
    std::istringstream ss(line);
    std::string token;
    size_t col_idx = 0;
    while (std::getline(ss, token, '|') && col_idx < columns.size()) {
        FieldValue fv;
        fv.type = columns[col_idx].type;
        if (fv.type == DataType::Int32) {
            fv.int_val = std::stoi(token);
        } else {
            fv.str_val = token;
        }
        rec.fields.push_back(fv);
        ++col_idx;
    }
    return rec;
}