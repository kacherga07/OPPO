#include <sstream>  
#include <iostream>
#include <fstream>  
#include <string>  
#include <ctime>  
#include <iomanip>  
#include <vector>  
#include <algorithm>

class files {
private:
    std::string file_name;
    tm creation_date; // Используем tm для хранения даты  
    int size;

public:
    files(const std::string& filename, const tm& creation_date, int size)
        : file_name(filename), creation_date(creation_date), size(size) {}

    void display(std::ostream& os) const { // Используем ostream для переменной вывода  
        os << "Имя файла: " << file_name << "\t";
        os << "Дата создания: " << std::put_time(&creation_date, "%Y.%m.%d") << "\t";
        os << "Размер: " << size << " Байт" << std::endl;
    }


    const std::string& getFilename() const {
        return file_name;
    }

    const tm& getCreationDate() const {
        return creation_date;
    }

    int getSize() const {
        return size;
    }
};

enum Choice {
    SizeSort,
    DateSort,
    NonSort,
    TimeRange,
    SizeRange
};

tm parseDate(const std::string& dateStr) {
    tm date = {};
    std::istringstream ss(dateStr);
    ss >> std::get_time(&date, "%Y.%m.%d");
    if (ss.fail()) {
        throw std::runtime_error("Неправильный формат даты");
    }
    return date;
}

files createfiles(const std::string& description) {
    std::istringstream stream(description);
    std::string filename;
    std::string dateStr;
    int size = 0;
    std::string temp;

    bool filenameSet = false;
    bool dateSet = false;
    bool sizeSet = false;

    while (stream >> temp) {
        if (temp.front() == '\"') {
            filename = temp.substr(1, temp.size() - 2); // Удаляем кавычки   
            filenameSet = true;
        }
        else if (temp.find('.') != std::string::npos && temp.size() <= 10) {
            dateStr = temp;
            dateSet = true;
        }
        else if (isdigit(temp[0])) {
            size = stoi(temp);
            sizeSet = true;
        }
    }

    if (!filenameSet or !dateSet or !sizeSet or size <= 0) {
        throw std::runtime_error("Invalid object description");
    }

    tm creation_date = parseDate(dateStr);
    return files(filename, creation_date, size);
}

std::vector<files> readFiles(const std::string& filename) {
    std::ifstream inputFile(filename);
    if (!inputFile.is_open()) {
        throw std::runtime_error("Не удалось открыть файл '" + filename + "'.");
    }

    std::vector<files> fileList;
    std::string description;

    while (getline(inputFile, description)) {
        try {
            files obj = createfiles(description);
            fileList.push_back(obj);
        }
        catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << "\n";
        }
    }

    return fileList;
}

void displayFiles(const std::vector<files>& fileList) {
    for (const auto& file : fileList) {
        file.display(std::cout);
    }
}

void sortFilesBySize(std::vector<files>& fileList) {
    std::sort(fileList.begin(), fileList.end(), [](const files& a, const files& b) {
        return a.getSize() > b.getSize();
        });
}

void sortFilesByDate(std::vector<files>& fileList) {
    std::sort(fileList.begin(), fileList.end(), [](const files& a, const files& b) {
        tm firstDate = a.getCreationDate();
        tm secondDate = b.getCreationDate();
        return mktime(&firstDate) < mktime(&secondDate);
        });
}

time_t toTimeT(const tm& date) {
    tm dateCopy = date;
    return mktime(&dateCopy);
}

std::vector<files> filterFilesByDateRange(const std::vector<files>& fileList,
                                          const tm& startDate,
                                          const tm& endDate) {
    std::vector<files> filteredFileList;
    const time_t startTime = toTimeT(startDate);
    const time_t endTime = toTimeT(endDate);

    for (const auto& file : fileList) {
        const time_t fileTime = toTimeT(file.getCreationDate());
        if (fileTime >= startTime && fileTime <= endTime) {
            filteredFileList.push_back(file);
        }
    }

    return filteredFileList;
}

std::vector<files> filterFilesBySizeRange(const std::vector<files>& fileList,
                                          int startSize,
                                          int endSize) {
    std::vector<files> filteredFileList;

    for (const auto& file : fileList) {
        const int size = file.getSize();
        if (size >= startSize && size <= endSize) {
            filteredFileList.push_back(file);
        }
    }

    return filteredFileList;
}

int main() {
    setlocale(0, "ru");

    std::vector<files> fileList;
    try {
        fileList = readFiles("in.txt");
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    int choice;
    std::cout << "Выберите метод сортировки:\n"
        << "0)По размеру файла (largest to smallest)\n"
        << "1) По дате создания\n"
        << "2) Без сортировки\n"
        << "3) Вывод по временному промежутку\n"
        << "4) Вывод по промежутку размеров\n"
        << "Выберите цифру (0-4): ";
    std::cin >> choice;

    switch (choice) {
    case SizeSort:
        sortFilesBySize(fileList);
        displayFiles(fileList);
        break;
    case DateSort:
        sortFilesByDate(fileList);
        displayFiles(fileList);
        break;
    case NonSort:
        displayFiles(fileList);
        break;
    case TimeRange:
    {
        std::string start_date_str, end_date_str;
        std::cout << "Введите начальную дату (ГГГГ.ММ.ДД): ";
        std::cin >> start_date_str;
        std::cout << "Введите конечную дату (ГГГГ.ММ.ДД): ";
        std::cin >> end_date_str;

        tm start_date = parseDate(start_date_str);
        tm end_date = parseDate(end_date_str);

        std::vector<files> filteredFileList =
            filterFilesByDateRange(fileList, start_date, end_date);

        // Вывод отфильтрованных файлов
        if (filteredFileList.empty()) {
            std::cout << "Файлов, созданных в указанном диапазоне дат, нет.\n";
        }
        else {
            std::cout << "Список файлов, созданных в диапазоне дат " << start_date_str << " - " << end_date_str << ":" << std::endl;
            displayFiles(filteredFileList);
        }
        break;
    }
    case SizeRange:
    {
        int start_size, end_size;
        std::cout << "Введите начальный размер файла: ";
        std::cin >> start_size;
        std::cout << "Введите конечный размер файла: ";
        std::cin >> end_size;

        std::vector<files> filteredFileList =
            filterFilesBySizeRange(fileList, start_size, end_size);

        // Вывод отфильтрованных файлов
        if (filteredFileList.empty()) {
            std::cout << "Файлов, созданных в указанном диапазоне размеров, нет.\n";
        }
        else {
            std::cout << "Список файлов, созданных в диапазоне размеров " << start_size << " - " << end_size << ":" << std::endl;
            displayFiles(filteredFileList);
        }
        break;
    }
    default:
        std::cout << "Такого числа нет в списке.\n";
        return 1;
    }

    return 0;
}

