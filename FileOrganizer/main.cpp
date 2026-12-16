#include <algorithm>
#include <chrono>
#include <cctype>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace fs = std::filesystem;

std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

std::string categoryFor(const fs::path& file) {
    const std::string ext = lower(file.extension().string());

    static const std::map<std::string, std::string> categories = {
        {".jpg", "Images"}, {".jpeg", "Images"}, {".png", "Images"},
        {".gif", "Images"}, {".bmp", "Images"}, {".webp", "Images"},
        {".mp4", "Videos"}, {".mkv", "Videos"}, {".avi", "Videos"},
        {".mov", "Videos"}, {".wmv", "Videos"},
        {".mp3", "Music"}, {".wav", "Music"}, {".flac", "Music"},
        {".ogg", "Music"}, {".m4a", "Music"},
        {".pdf", "Documents"}, {".doc", "Documents"}, {".docx", "Documents"},
        {".txt", "Documents"}, {".rtf", "Documents"}, {".odt", "Documents"},
        {".xls", "Documents"}, {".xlsx", "Documents"}, {".ppt", "Documents"},
        {".pptx", "Documents"}, {".csv", "Documents"},
        {".zip", "Archives"}, {".rar", "Archives"}, {".7z", "Archives"},
        {".tar", "Archives"}, {".gz", "Archives"}
    };

    const auto it = categories.find(ext);
    return it == categories.end() ? "Other" : it->second;
}

std::string csvEscape(const std::string& value) {
    std::string result = "\"";
    for (char c : value) {
        if (c == '"') result += "\"\"";
        else result += c;
    }
    return result + "\"";
}

int main() {
    std::cout << "=====================================\n";
    std::cout << "       FILE ORGANIZER \n";
    std::cout << "=====================================\n\n";

    std::cout << "Enter the folder path to organize:\n> ";
    std::string folderInput;
    std::getline(std::cin, folderInput);

    if (folderInput.empty()) {
        std::cout << "Error: folder path cannot be empty.\n";
        return 1;
    }

    // Remove optional quotation marks copied from Windows Explorer.
    if (folderInput.size() >= 2 && folderInput.front() == '"' &&
        folderInput.back() == '"') {
        folderInput = folderInput.substr(1, folderInput.size() - 2);
    }

    std::error_code ec;
    const fs::path folder = fs::absolute(fs::path(folderInput), ec);

    if (ec || !fs::exists(folder) || !fs::is_directory(folder)) {
        std::cout << "Error: the specified folder does not exist.\n";
        return 1;
    }

    std::cout << "\nOptional: enter how many seconds manual sorting took.\n";
    std::cout << "Enter 0 if you have not measured it: ";
    double manualSeconds = 0.0;
    if (!(std::cin >> manualSeconds) || manualSeconds < 0.0) {
        std::cout << "Invalid time value.\n";
        return 1;
    }

    struct MovePlan {
        fs::path source;
        fs::path destination;
    };

    std::vector<MovePlan> plan;

    for (const auto& entry : fs::directory_iterator(folder, ec)) {
        if (ec) break;
        if (!entry.is_regular_file()) continue;

        // Keep the program's report outside the sorting process.
        if (entry.path().filename() == "organizer_metrics.csv") continue;

        const std::string category = categoryFor(entry.path());
        plan.push_back({entry.path(), folder / category / entry.path().filename()});
    }

    if (ec) {
        std::cout << "Error while reading the folder: " << ec.message() << "\n";
        return 1;
    }

    if (plan.empty()) {
        std::cout << "\nNo files found to organize.\n";
        return 0;
    }

    std::cout << "\nFiles found: " << plan.size() << "\n";
    std::cout << "Preview (nothing has been moved yet):\n\n";

    for (const auto& item : plan) {
        std::cout << item.source.filename().string()
                  << "  ->  " << item.destination.parent_path().filename().string()
                  << "/\n";
    }

    std::cout << "\nThe program will NOT overwrite existing files.\n";
    std::cout << "Continue and move these files? Type YES to confirm: ";

    std::string confirmation;
    std::cin >> confirmation;
    if (lower(confirmation) != "yes") {
        std::cout << "Cancelled. No files were moved.\n";
        return 0;
    }

    const auto start = std::chrono::steady_clock::now();
    std::size_t moved = 0;
    std::size_t skipped = 0;
    std::size_t failed = 0;

    for (const auto& item : plan) {
        std::error_code moveError;

        fs::create_directories(item.destination.parent_path(), moveError);
        if (moveError) {
            ++failed;
            std::cout << "Could not create folder for: "
                      << item.source.filename().string() << "\n";
            continue;
        }

        if (fs::exists(item.destination)) {
            ++skipped;
            std::cout << "Skipped (file already exists): "
                      << item.source.filename().string() << "\n";
            continue;
        }

        fs::rename(item.source, item.destination, moveError);
        if (moveError) {
            ++failed;
            std::cout << "Could not move: " << item.source.filename().string()
                      << " (" << moveError.message() << ")\n";
        } else {
            ++moved;
        }
    }

    const auto finish = std::chrono::steady_clock::now();
    const double automaticSeconds =
        std::chrono::duration<double>(finish - start).count();

    const fs::path metricsPath = fs::current_path() / "organizer_metrics.csv";
    const bool fileExists = fs::exists(metricsPath);

    std::ofstream metrics(metricsPath, std::ios::app);
    if (metrics) {
        if (!fileExists) {
            metrics << "date,folder,manual_seconds,automatic_seconds,moved,skipped,failed\n";
        }

        const std::time_t now = std::time(nullptr);
        std::tm localTime{};
#ifdef _WIN32
        localtime_s(&localTime, &now);
#else
        localtime_r(&now, &localTime);
#endif
        metrics << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S") << ','
                << csvEscape(folder.string()) << ','
                << manualSeconds << ','
                << std::fixed << std::setprecision(6) << automaticSeconds << ','
                << moved << ',' << skipped << ',' << failed << '\n';
    } else {
        std::cout << "\nWarning: could not write the metrics CSV file.\n";
    }

    std::cout << "\n========== RESULT ==========\n";
    std::cout << "Moved:   " << moved << "\n";
    std::cout << "Skipped: " << skipped << "\n";
    std::cout << "Failed:  " << failed << "\n";
    std::cout << "Automatic time: " << std::fixed << std::setprecision(6)
              << automaticSeconds << " seconds\n";

    if (manualSeconds > 0.0 && automaticSeconds > 0.0) {
        const double saved = manualSeconds - automaticSeconds;
        std::cout << "Manual time:    " << manualSeconds << " seconds\n";
        std::cout << "Time saved:     " << saved << " seconds\n";
        if (saved > 0.0) {
            std::cout << "The automated process was faster.\n";
        } else {
            std::cout << "The measured automated run was not faster this time.\n";
        }
    } else {
        std::cout << "Manual time was not provided, so no speed comparison was calculated.\n";
    }

    std::cout << "\nMetrics saved to: " << metricsPath.string() << "\n";
    std::cout << "Done.\n";
    return 0;
}
