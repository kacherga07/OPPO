#include <algorithm>
#include <cctype>
#include <clocale>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

class File {
 public:
  File(const std::string& name, const std::tm& creation_date, int size)
      : name_(name), creation_date_(creation_date), size_(size) {}

  const std::string& name() const { return name_; }
  const std::tm& creation_date() const { return creation_date_; }
  int size() const { return size_; }

 private:
  std::string name_;
  std::tm creation_date_;
  int size_;
};

enum class Choice {
  kSortBySize,
  kSortByDate,
  kNoSort,
  kFilterByDateRange,
  kFilterBySizeRange,
};

std::tm ParseDate(const std::string& text) {
  std::tm date = {};
  std::istringstream input(text);
  input >> std::get_time(&date, "%Y.%m.%d");
  if (input.fail()) {
    throw std::runtime_error("Неправильный формат даты");
  }
  return date;
}

File ParseFile(const std::string& description) {
  std::istringstream input(description);
  std::string name;
  std::string date_text;
  int size = 0;
  std::string token;
  bool name_is_set = false;
  bool date_is_set = false;
  bool size_is_set = false;

  while (input >> token) {
    if (token.size() >= 2 && token.front() == '"' && token.back() == '"') {
      name = token.substr(1, token.size() - 2);
      name_is_set = true;
    } else if (token.find('.') != std::string::npos &&
               token.size() <= 10) {
      date_text = token;
      date_is_set = true;
    } else if (!token.empty() &&
               std::isdigit(static_cast<unsigned char>(token.front()))) {
      size = std::stoi(token);
      size_is_set = true;
    }
  }

  if (!name_is_set || !date_is_set || !size_is_set || size <= 0) {
    throw std::runtime_error("Invalid object description");
  }

  return File(name, ParseDate(date_text), size);
}

std::vector<File> ReadFiles(const std::string& filename) {
  std::ifstream input(filename);
  if (!input.is_open()) {
    throw std::runtime_error("Не удалось открыть файл '" + filename + "'.");
  }

  std::vector<File> files;
  std::string description;
  while (std::getline(input, description)) {
    try {
      files.push_back(ParseFile(description));
    } catch (const std::exception& error) {
      std::cerr << "Error: " << error.what() << '\n';
    }
  }
  return files;
}

void PrintFile(const File& file) {
  std::cout << "Имя файла: " << file.name() << '\t'
            << "Дата создания: "
            << std::put_time(&file.creation_date(), "%Y.%m.%d") << '\t'
            << "Размер: " << file.size() << " Байт\n";
}

void PrintFiles(const std::vector<File>& files) {
  for (const File& file : files) {
    PrintFile(file);
  }
}

std::time_t ToTime(const std::tm& date) {
  std::tm copy = date;
  return std::mktime(&copy);
}

void SortFilesBySize(std::vector<File>& files) {
  std::sort(files.begin(), files.end(),
            [](const File& first, const File& second) {
              return first.size() > second.size();
            });
}

void SortFilesByDate(std::vector<File>& files) {
  std::sort(files.begin(), files.end(),
            [](const File& first, const File& second) {
              return ToTime(first.creation_date()) <
                     ToTime(second.creation_date());
            });
}

std::vector<File> FilterFilesByDateRange(const std::vector<File>& files,
                                         const std::tm& start_date,
                                         const std::tm& end_date) {
  std::vector<File> filtered_files;
  const std::time_t start_time = ToTime(start_date);
  const std::time_t end_time = ToTime(end_date);

  for (const File& file : files) {
    const std::time_t file_time = ToTime(file.creation_date());
    if (file_time >= start_time && file_time <= end_time) {
      filtered_files.push_back(file);
    }
  }
  return filtered_files;
}

std::vector<File> FilterFilesBySizeRange(const std::vector<File>& files,
                                         int minimum_size,
                                         int maximum_size) {
  std::vector<File> filtered_files;
  for (const File& file : files) {
    if (file.size() >= minimum_size && file.size() <= maximum_size) {
      filtered_files.push_back(file);
    }
  }
  return filtered_files;
}

void PrintMenu() {
  std::cout << "Выберите действие:\n"
            << "0) По размеру файла (от большего к меньшему)\n"
            << "1) По дате создания\n"
            << "2) Без сортировки\n"
            << "3) Вывод по временному промежутку\n"
            << "4) Вывод по промежутку размеров\n"
            << "Выберите цифру (0-4): ";
}

Choice ReadChoice() {
  int value;
  if (!(std::cin >> value) || value < 0 || value > 4) {
    throw std::runtime_error("Такого числа нет в списке");
  }
  return static_cast<Choice>(value);
}

std::tm ReadDate(const std::string& prompt) {
  std::cout << prompt;
  std::string text;
  if (!(std::cin >> text)) {
    throw std::runtime_error("Не удалось прочитать дату");
  }
  return ParseDate(text);
}

int ReadSize(const std::string& prompt) {
  std::cout << prompt;
  int size;
  if (!(std::cin >> size)) {
    throw std::runtime_error("Не удалось прочитать размер");
  }
  return size;
}

void ShowFilesByDateRange(const std::vector<File>& files) {
  const std::tm start_date =
      ReadDate("Введите начальную дату (ГГГГ.ММ.ДД): ");
  const std::tm end_date =
      ReadDate("Введите конечную дату (ГГГГ.ММ.ДД): ");
  if (ToTime(start_date) > ToTime(end_date)) {
    throw std::runtime_error("Начальная дата больше конечной");
  }

  const std::vector<File> filtered_files =
      FilterFilesByDateRange(files, start_date, end_date);
  if (filtered_files.empty()) {
    std::cout << "Файлов в указанном диапазоне дат нет.\n";
    return;
  }

  std::cout << "Список файлов, созданных в диапазоне дат "
            << std::put_time(&start_date, "%Y.%m.%d") << " - "
            << std::put_time(&end_date, "%Y.%m.%d") << ":\n";
  PrintFiles(filtered_files);
}

void ShowFilesBySizeRange(const std::vector<File>& files) {
  const int minimum_size = ReadSize("Введите начальный размер файла: ");
  const int maximum_size = ReadSize("Введите конечный размер файла: ");
  if (minimum_size > maximum_size) {
    throw std::runtime_error("Начальный размер больше конечного");
  }

  const std::vector<File> filtered_files =
      FilterFilesBySizeRange(files, minimum_size, maximum_size);
  if (filtered_files.empty()) {
    std::cout << "Файлов в указанном диапазоне размеров нет.\n";
    return;
  }

  std::cout << "Список файлов, созданных в диапазоне размеров "
            << minimum_size << " - " << maximum_size << ":\n";
  PrintFiles(filtered_files);
}

void ProcessChoice(Choice choice, std::vector<File>& files) {
  switch (choice) {
    case Choice::kSortBySize:
      SortFilesBySize(files);
      PrintFiles(files);
      break;
    case Choice::kSortByDate:
      SortFilesByDate(files);
      PrintFiles(files);
      break;
    case Choice::kNoSort:
      PrintFiles(files);
      break;
    case Choice::kFilterByDateRange:
      ShowFilesByDateRange(files);
      break;
    case Choice::kFilterBySizeRange:
      ShowFilesBySizeRange(files);
      break;
  }
}

int main() {
  std::setlocale(LC_ALL, "ru");
  try {
    std::vector<File> files = ReadFiles("in.txt");
    PrintMenu();
    ProcessChoice(ReadChoice(), files);
  } catch (const std::exception& error) {
    std::cerr << "Error: " << error.what() << '\n';
    return 1;
  }
  return 0;
}
