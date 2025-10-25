#include "storage/wal.h"
#include "common/logger.h"
#include "common/utils.h"
#include <sstream>
#include <iomanip>
#include <algorithm>

namespace kvstore {
namespace storage {

WriteAheadLog::WriteAheadLog(const std::string& directory)
    : directory_(directory), file_index_(0), size_(0) {
    if (!utils::file_exists(directory_)) {
        utils::create_directory(directory_);
    }
    open_log_file();
}

WriteAheadLog::~WriteAheadLog() {
    if (write_stream_.is_open()) {
        write_stream_.close();
    }
}

bool WriteAheadLog::append(const WALEntry& entry) {
    std::lock_guard<std::mutex> lock(mutex_);
    return write_entry(entry);
}

std::vector<WALEntry> WriteAheadLog::read_all() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<WALEntry> entries;
    
    // Find all WAL files
    auto files = utils::list_directory(directory_);
    std::sort(files.begin(), files.end());
    
    for (const auto& filename : files) {
        if (filename.find("wal_") != 0) {
            continue;
        }
        
        std::string filepath = directory_ + "/" + filename;
        std::ifstream input(filepath, std::ios::binary);
        
        if (!input.is_open()) {
            LOG_ERROR("Failed to open WAL file: ", filepath);
            continue;
        }
        
        while (input.peek() != EOF) {
            WALEntry entry;
            
            // Read entry type
            uint8_t type;
            input.read(reinterpret_cast<char*>(&type), sizeof(type));
            entry.type = static_cast<WALEntryType>(type);
            
            // Read timestamp
            input.read(reinterpret_cast<char*>(&entry.timestamp), sizeof(entry.timestamp));
            
            // Read index
            input.read(reinterpret_cast<char*>(&entry.index), sizeof(entry.index));
            
            // Read key length and key
            uint32_t key_len;
            input.read(reinterpret_cast<char*>(&key_len), sizeof(key_len));
            entry.key.resize(key_len);
            input.read(&entry.key[0], key_len);
            
            // Read value length and value
            uint32_t value_len;
            input.read(reinterpret_cast<char*>(&value_len), sizeof(value_len));
            entry.value.resize(value_len);
            input.read(&entry.value[0], value_len);
            
            if (input.good()) {
                entries.push_back(entry);
            }
        }
        
        input.close();
    }
    
    LOG_INFO("Recovered ", entries.size(), " entries from WAL");
    return entries;
}

bool WriteAheadLog::checkpoint(uint64_t up_to_index) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // For simplicity, just rotate the log file
    // In production, you'd keep entries after up_to_index
    LOG_INFO("Checkpointing WAL up to index ", up_to_index);
    
    if (write_stream_.is_open()) {
        write_stream_.close();
    }
    
    file_index_++;
    size_ = 0;
    
    return open_log_file();
}

bool WriteAheadLog::sync() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (write_stream_.is_open()) {
        write_stream_.flush();
        return write_stream_.good();
    }
    return false;
}

bool WriteAheadLog::rotate() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (write_stream_.is_open()) {
        write_stream_.close();
    }
    
    file_index_++;
    size_ = 0;
    
    return open_log_file();
}

bool WriteAheadLog::open_log_file() {
    std::string filename = get_log_filename();
    write_stream_.open(filename, std::ios::binary | std::ios::app);
    
    if (!write_stream_.is_open()) {
        LOG_ERROR("Failed to open WAL file: ", filename);
        return false;
    }
    
    LOG_INFO("Opened WAL file: ", filename);
    return true;
}

bool WriteAheadLog::write_entry(const WALEntry& entry) {
    if (!write_stream_.is_open()) {
        return false;
    }
    
    // Write entry type
    uint8_t type = static_cast<uint8_t>(entry.type);
    write_stream_.write(reinterpret_cast<const char*>(&type), sizeof(type));
    
    // Write timestamp
    write_stream_.write(reinterpret_cast<const char*>(&entry.timestamp), 
                       sizeof(entry.timestamp));
    
    // Write index
    write_stream_.write(reinterpret_cast<const char*>(&entry.index), 
                       sizeof(entry.index));
    
    // Write key length and key
    uint32_t key_len = entry.key.size();
    write_stream_.write(reinterpret_cast<const char*>(&key_len), sizeof(key_len));
    write_stream_.write(entry.key.data(), key_len);
    
    // Write value length and value
    uint32_t value_len = entry.value.size();
    write_stream_.write(reinterpret_cast<const char*>(&value_len), sizeof(value_len));
    write_stream_.write(entry.value.data(), value_len);
    
    write_stream_.flush();
    
    size_ += sizeof(type) + sizeof(entry.timestamp) + sizeof(entry.index) +
             sizeof(key_len) + key_len + sizeof(value_len) + value_len;
    
    return write_stream_.good();
}

std::string WriteAheadLog::get_log_filename() const {
    std::ostringstream oss;
    oss << directory_ << "/wal_" << std::setfill('0') << std::setw(6) 
        << file_index_ << ".log";
    return oss.str();
}

} // namespace storage
} // namespace kvstore

