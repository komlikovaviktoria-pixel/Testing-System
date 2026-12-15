#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <algorithm>
#include <windows.h>
#include "sqlite3.h"

using namespace std;

// Класс для управления базой данных SQLite
class Database {
private:
    sqlite3* db;

public:
    Database(const string& dbName) {
        if (sqlite3_open(dbName.c_str(), &db) != SQLITE_OK) {
            cerr << "Ошибка открытия БД: " << sqlite3_errmsg(db) << endl;
        }
        else {
            createTables();
        }
    }

    ~Database() {
        sqlite3_close(db);
    }

    void createTables() {
        const char* sqlTests = R"(
CREATE TABLE IF NOT EXISTS tests (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    title TEXT,
    subject TEXT,
    tutor_fio TEXT
);
)";
        const char* sqlQuestions = R"(
CREATE TABLE IF NOT EXISTS questions (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    test_id INTEGER,
    question_text TEXT,
    options_text TEXT,
    correct_indices TEXT
);
)";
        const char* sqlResults = R"(
CREATE TABLE IF NOT EXISTS results (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    student_fio TEXT,
    student_info TEXT,
    test_title TEXT,
    subject TEXT,
    score INTEGER,
    total INTEGER
);
)";
        char* errMsg = nullptr;
        for (const char* sql : { sqlTests, sqlQuestions, sqlResults }) {
            if (sqlite3_exec(db, sql, nullptr, nullptr, &errMsg) != SQLITE_OK) {
                cerr << "Ошибка создания таблицы: " << errMsg << endl;
                sqlite3_free(errMsg);
            }
        }
    }

    int insertTest(const string& title, const string& subject, const string& tutorFio) {
        string sql = "INSERT INTO tests (title, subject, tutor_fio) VALUES ('" +
            title + "', '" + subject + "', '" + tutorFio + "');";
        char* errMsg = nullptr;
        if (sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg) != SQLITE_OK) {
            cerr << "Ошибка записи теста в БД: " << errMsg << endl;
            sqlite3_free(errMsg);
            return -1;
        }
        return static_cast<int>(sqlite3_last_insert_rowid(db));
    }

    void insertQuestion(int testId, const string& text, const string& optionsJoined, const string& correctJoined) {
        string sql = "INSERT INTO questions (test_id, question_text, options_text, correct_indices) VALUES (" +
            to_string(testId) + ", '" + text + "', '" + optionsJoined + "', '" + correctJoined + "');";
        char* errMsg = nullptr;
        if (sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg) != SQLITE_OK) {
            cerr << "Ошибка записи вопроса в БД: " << errMsg << endl;
            sqlite3_free(errMsg);
        }
    }

    void insertResult(const string& studentFio, const string& studentInfo,
        const string& testTitle, const string& subject, int score, int total) {
        string sql = "INSERT INTO results (student_fio, student_info, test_title, subject, score, total) VALUES ('" +
            studentFio + "', '" + studentInfo + "', '" + testTitle + "', '" +
            subject + "', " + to_string(score) + ", " + to_string(total) + ");";
        char* errMsg = nullptr;
        if (sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg) != SQLITE_OK) {
            cerr << "Ошибка сохранения результата: " << errMsg << endl;
            sqlite3_free(errMsg);
        }
        else {
            cout << "[БД] Результат тестирования сохранен!" << endl;
        }
    }

    void showAvailableTests() {
        const char* sql = "SELECT id, title, subject, tutor_fio FROM tests;";
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
            cout << "\n=== Список доступных тестов ===" << endl;
            bool hasAny = false;
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                hasAny = true;
                int id = sqlite3_column_int(stmt, 0);
                const unsigned char* title = sqlite3_column_text(stmt, 1);
                const unsigned char* subject = sqlite3_column_text(stmt, 2);
                const unsigned char* tutor = sqlite3_column_text(stmt, 3);
                cout << "ID: " << id << " | Тест: \"" << title
                    << "\" | Предмет: " << subject << " | Тьютор: " << tutor << endl;
            }
            if (!hasAny) {
                cout << "Доступных тестов пока нет." << endl;
            }
            cout << "=================================" << endl;
            sqlite3_finalize(stmt);
        }
        else {
            cerr << "Ошибка чтения тестов: " << sqlite3_errmsg(db) << endl;
        }
    }

    void showAllResults() {
        const char* sql = "SELECT id, student_fio, student_info, test_title, subject, score, total FROM results;";
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
            cout << "\n=== Результаты прохождения тестов ===" << endl;
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                int id = sqlite3_column_int(stmt, 0);
                const unsigned char* fio = sqlite3_column_text(stmt, 1);
                const unsigned char* info = sqlite3_column_text(stmt, 2);
                const unsigned char* title = sqlite3_column_text(stmt, 3);
                const unsigned char* subject = sqlite3_column_text(stmt, 4);
                int score = sqlite3_column_int(stmt, 5);
                int total = sqlite3_column_int(stmt, 6);

                cout << "ID: " << id << " | Студент: " << fio << " (" << info << ")"
                    << "\nПредмет: " << subject << " | Тест: \"" << title << "\""
                    << " | Баллы: " << score << " из " << total
                    << "\n----------------------------------------" << endl;
            }
            sqlite3_finalize(stmt);
        }
        else {
            cerr << "Ошибка чтения результатов: " << sqlite3_errmsg(db) << endl;
        }
    }

    sqlite3* getHandle() { return db; }
};

// Базовый класс пользователя
class Person {
private:
    string email;
protected:
    string fio;
    string phone;

public:
    void input() {
        cout << "Введите ваше ФИО: ";
        getline(cin >> ws, fio);
        cout << "Введите ваш номер телефона: ";
        cin >> phone;
        cout << "Введите ваш email: ";
        cin >> email;
    }

    void authorize() {
        cout << "--- Авторизация ---" << endl;
        cout << "Пользователь: " << fio << endl;
        string password;
        cout << "Введите пароль для " << email << ": ";
        cin >> password;

        if (password == "12345") {
            cout << "Успешный вход в систему!" << endl;
            cout << "-------------------" << endl;
            if (email == "tutor@gmail.com") {
                cout << "Вы вошли как Тьютор" << endl;
            }
            else {
                cout << "Вы вошли как Студент" << endl;
            }
            cout << "-------------------" << endl;
        }
        else {
            cout << "Ошибка: неверный пароль. Программа завершена." << endl;
            exit(0);
        }
    }

    string getFio() { return fio; }
    string getPhone() { return phone; }
    string getEmail() { return email; }
    void setData(string f, string p, string e) { fio = f; phone = p; email = e; }
};

// Вопрос закрытого типа (выбор одного или более вариантов из N)
class Question {
private:
    string text;
    vector<string> options;
    vector<int> correctNumbers;

    bool isValidSelection(const vector<int>& selected) {
        if (selected.empty()) return false;
        for (int num : selected) {
            if (num < 1 || num > static_cast<int>(options.size())) {
                return false;
            }
        }
        return true;
    }

public:
    Question(string qText = "") : text(qText) {}

    void addOption(const string& optText, bool isCorrect) {
        options.push_back(optText);
        if (isCorrect) {
            correctNumbers.push_back(static_cast<int>(options.size()));
        }
    }

    bool checkAnswer(const vector<int>& selected) {
        if (!isValidSelection(selected)) return false;
        if (selected.size() != correctNumbers.size()) return false;
        for (int s : selected) {
            if (find(correctNumbers.begin(), correctNumbers.end(), s) == correctNumbers.end()) {
                return false;
            }
        }
        return true;
    }

    void print() {
        cout << "\nВопрос: " << text << endl;
        for (size_t i = 0; i < options.size(); ++i) {
            cout << "  " << (i + 1) << ") " << options[i] << endl;
        }
    }

    string getText() { return text; }
    vector<string> getOptions() { return options; }
    vector<int> getCorrectNumbers() { return correctNumbers; }
};

// Класс теста по определенному предмету
class Test {
protected:
    string subject;
    string title;
    vector<Question> questions;

public:
    Test(string tTitle = "", string tSubject = "") : title(tTitle), subject(tSubject) {}

    void addQuestion(const Question& q) {
        questions.push_back(q);
    }

    string getTitle() { return title; }
    string getSubject() { return subject; }
    int getQuestionCount() { return static_cast<int>(questions.size()); }
    vector<Question>& getQuestions() { return questions; }
};

// Класс Тьютора — создает тест и вопросы закрытого типа по предмету
class Tutor : public Person {
private:
    string department;

public:
    void setDepartment(string dep) { department = dep; }
    string getDepartment() { return department; }

    void createTestInteractive(Database& db) {
        string title, subject;
        int qCount = 0;

        cout << "---- Создание теста тьютором ----\n";
        cout << "Введите предмет: ";
        getline(cin >> ws, subject);
        cout << "Введите название теста: ";
        getline(cin, title);
        cout << "Сколько вопросов закрытого типа добавить? ";
        cin >> qCount;

        int testId = db.insertTest(title, subject, fio);
        if (testId == -1) return;

        for (int i = 0; i < qCount; ++i) {
            string qText;
            int nOptions = 0;
            cout << "\n--- Вопрос №" << (i + 1) << " ---\n";
            cout << "Введите текст вопроса: ";
            getline(cin >> ws, qText);
            cout << "Введите количество вариантов ответа (N): ";
            cin >> nOptions;

            Question q(qText);
            string optionsJoined = "";
            for (int j = 0; j < nOptions; ++j) {
                string opt;
                cout << "Вариант " << (j + 1) << ": ";
                getline(cin >> ws, opt);
                q.addOption(opt, false);
                if (j > 0) optionsJoined += "|";
                optionsJoined += opt;
            }

            int corrCount = 0;
            cout << "Сколько правильных вариантов (1 или более)? ";
            cin >> corrCount;

            string correctJoined = "";
            for (int k = 0; k < corrCount; ++k) {
                int num;
                cout << "Введите номер правильного варианта #" << (k + 1) << ": ";
                cin >> num;
                if (k > 0) correctJoined += ",";
                correctJoined += to_string(num);
            }

            db.insertQuestion(testId, qText, optionsJoined, correctJoined);
        }

        cout << "\nТест \"" << title << "\" по предмету \"" << subject << "\" успешно сохранен в БД!" << endl;
    }

    void viewResults(Database& db) {
        db.showAllResults();
    }
};

// Вспомогательная разборка строки с числами вида "1, 2" или "1 2"
static vector<int> parseNumbers(const string& line) {
    vector<int> result;
    string cleaned = line;
    for (char& ch : cleaned) {
        if (ch == ',' || ch == ';') ch = ' ';
    }
    stringstream ss(cleaned);
    int val;
    while (ss >> val) {
        result.push_back(val);
    }
    return result;
}

static vector<string> splitByPipe(const string& s) {
    vector<string> parts;
    stringstream ss(s);
    string item;
    while (getline(ss, item, '|')) {
        parts.push_back(item);
    }
    return parts;
}

// Класс Студента — просматривает список доступных тестов и отвечает на вопросы
class Student : public Person {
private:
    unsigned short year;
    string group;
    string gradebookNumber;

public:
    Student() {
        year = 1;
        group = "";
        gradebookNumber = "";
    }

    void inputStudentInfo() {
        cout << "Введите курс: ";
        cin >> year;
        cout << "Введите учебную группу: ";
        cin >> group;
        cout << "Введите номер зачетной книжки: ";
        cin >> gradebookNumber;
    }

    string getStudentInfo() {
        return to_string(year) + " курс, гр. " + group + ", зач. №" + gradebookNumber;
    }

    void browseTests(Database& db) {
        db.showAvailableTests();
    }

    void takeTest(Database& db) {
        db.showAvailableTests();
        int chosenId = 0;
        cout << "Введите ID теста для прохождения (0 - отмена): ";
        cin >> chosenId;
        if (chosenId == 0) return;

        string testTitle = "", testSubject = "";
        string sqlTest = "SELECT title, subject FROM tests WHERE id = " + to_string(chosenId) + ";";
        sqlite3_stmt* stmtTest;
        if (sqlite3_prepare_v2(db.getHandle(), sqlTest.c_str(), -1, &stmtTest, nullptr) == SQLITE_OK) {
            if (sqlite3_step(stmtTest) == SQLITE_ROW) {
                testTitle = reinterpret_cast<const char*>(sqlite3_column_text(stmtTest, 0));
                testSubject = reinterpret_cast<const char*>(sqlite3_column_text(stmtTest, 1));
            }
            else {
                cout << "Тест с таким ID не найден." << endl;
                sqlite3_finalize(stmtTest);
                return;
            }
            sqlite3_finalize(stmtTest);
        }

        string sqlQ = "SELECT question_text, options_text, correct_indices FROM questions WHERE test_id = " + to_string(chosenId) + ";";
        sqlite3_stmt* stmtQ;
        int score = 0;
        int total = 0;

        if (sqlite3_prepare_v2(db.getHandle(), sqlQ.c_str(), -1, &stmtQ, nullptr) == SQLITE_OK) {
            cout << "\n=== Прохождение теста: \"" << testTitle << "\" (" << testSubject << ") ===" << endl;
            cout << "Укажите номер(а) правильных вариантов (например: 1 или 1 3): " << endl;

            while (sqlite3_step(stmtQ) == SQLITE_ROW) {
                total++;
                string qText = reinterpret_cast<const char*>(sqlite3_column_text(stmtQ, 0));
                string optJoined = reinterpret_cast<const char*>(sqlite3_column_text(stmtQ, 1));
                string corrJoined = reinterpret_cast<const char*>(sqlite3_column_text(stmtQ, 2));

                Question q(qText);
                vector<string> opts = splitByPipe(optJoined);
                vector<int> corrNums = parseNumbers(corrJoined);

                for (size_t i = 0; i < opts.size(); ++i) {
                    bool isCorr = find(corrNums.begin(), corrNums.end(), static_cast<int>(i + 1)) != corrNums.end();
                    q.addOption(opts[i], isCorr);
                }

                q.print();
                cout << "Ваш ответ: ";
                string answerLine;
                getline(cin >> ws, answerLine);
                vector<int> userSelected = parseNumbers(answerLine);

                if (q.checkAnswer(userSelected)) {
                    cout << "Верно!" << endl;
                    score++;
                }
                else {
                    cout << "Неверно." << endl;
                }
            }
            sqlite3_finalize(stmtQ);
        }

        cout << "\nИтоговый результат: " << score << " из " << total << endl;
        db.insertResult(fio, getStudentInfo(), testTitle, testSubject, score, total);
    }
};

int main() {
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);

    Database db("testing_system.db");

    Person user;
    user.input();
    user.authorize();

    if (user.getEmail() == "tutor@gmail.com") {
        Tutor tutor;
        tutor.setData(user.getFio(), user.getPhone(), user.getEmail());
        int act = 0;
        do {
            cout << "\n1 - Создать тест по предмету\n2 - Просмотреть результаты студентов\n0 - Выход\nВыбор: ";
            cin >> act;
            if (act == 1) tutor.createTestInteractive(db);
            else if (act == 2) tutor.viewResults(db);
        } while (act != 0);
    }
    else {
        Student student;
        student.setData(user.getFio(), user.getPhone(), user.getEmail());
        student.inputStudentInfo();
        int act = 0;
        do {
            cout << "\n1 - Просмотреть доступные тесты\n2 - Пройти тест\n0 - Выход\nВыбор: ";
            cin >> act;
            if (act == 1) student.browseTests(db);
            else if (act == 2) student.takeTest(db);
        } while (act != 0);
    }

    return 0;
}