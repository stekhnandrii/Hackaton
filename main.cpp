
#include <iostream>
#include <iomanip>
#include <string>
#include <cctype>
 
using namespace std;
#ifdef __EMSCRIPTEN__
#include <emscripten.h>

EM_ASYNC_JS(char*, js_read_line, (const char* promptPtr), {
    const promptText = UTF8ToString(promptPtr);
    if (promptText) {
        const out = document.getElementById('terminal-output');
        out.textContent += promptText;
        out.scrollTop = out.scrollHeight;
    }
    const str = await window.waitForTerminalInput();
    return stringToNewUTF8(str);
});

bool readInputLine(string& line, const string& prompt = "") {
    char* res = js_read_line(prompt.c_str());
    if (!res) return false;
    line = res;
    free(res);
    return true;
}
#else
bool readInputLine(string& line, const string& prompt = "") {
    if (!prompt.empty()) cout << prompt;
    return static_cast<bool>(getline(cin, line));
}
#endif
struct Book{
    int id;
    string title;
    string author;
    int year;
    int totalCopies;
    int availableCopies;
    int borrowCount;
};
 
// Друкує один рядок таблиці книг: │ ID │ Title │ Author │ Year │ Avail/Total │ Borrows │
ostream& operator<<(ostream& os, const Book& b){
    string title = b.title;
    if (title.size() > 26) title = title.substr(0, 23) + "...";
    string author = b.author;
    if (author.size() > 20) author = author.substr(0, 17) + "...";
    string copiesStr = to_string(b.availableCopies) + "/" + to_string(b.totalCopies);

    os << "| " << setw(4) << right << b.id << " | " << setw(26) << left << title << " | " << setw(20) << left << author
    << " | " << setw(6) << right << b.year << " | " << setw(11) << right << copiesStr << " | " << setw(6) << right << b.borrowCount << " |";
    return os;
}
 
struct BookCatalog{
    Book* items = nullptr;
    int size = 0;
    int capacity = 0;
    int nextId = 1;
};
 
struct LoanNode{
    int bookId;
    string readerName;
    int issueDay;
    LoanNode* prev = nullptr;
    LoanNode* next = nullptr;
};
 
struct LoanList{
    LoanNode* head = nullptr;
    LoanNode* tail = nullptr;
    int size = 0;
};
 
enum class OperationType { BORROW, RETURN };
 
struct UndoNode{
    OperationType type;
    int bookId;
    string readerName;
    int issueDay;
    int returnDay;
    int finePaid;
    UndoNode* next = nullptr;
};
 
struct UndoStack{
    UndoNode* top = nullptr;
    int size = 0;
};
 
struct LibrarySystem{
    BookCatalog catalog;
    LoanList loans;
    UndoStack history;
};
 
string trim(const string& s){
    size_t start = 0;
    while(start < s.size() && isspace((unsigned char)s[start])){
        start++;
    }
    if (start == s.size()){
        return "";
    }
    size_t end = s.size() - 1;
    while(end > start && isspace((unsigned char)s[end])){
        end--;
    }
    return s.substr(start, end - start + 1);
}
 
string toLower(const string& s){
    string r = s;
    for(char& c : r) c = (char)tolower((unsigned char)c);
    return r;
}
 
int parseStrictInt(const string& raw, bool& ok){
    string s = trim(raw);
    ok = false;
    if(s.empty()){
        return 0;
    }
 
    size_t i = 0;
    bool negative = false;
    if(s[0] == '-'){ 
        negative = true; 
        i = 1; 
    }
    if(i >= s.size()){
        return 0;
    }
 
    for (size_t j = i; j < s.size(); ++j){
        if (!isdigit((unsigned char)s[j])){
            return 0;
        }
    }
 
    if (s.size() - i > 9){
        return 0;
    }
 
    long value = 0;
    for(size_t j = i; j < s.size(); ++j){
        value = value * 10 + (s[j] - '0');
    }
    if(negative){
        value = -value;
    }
    if(value < -2000000000L || value > 2000000000L){
        return 0;
    }
    ok = true;
    return (int)value;
}
 
bool isValidTitle(const string& s){
    if(s.empty() || s.size() > 60 || s.size() < 1){
        return false;
    }
    bool hasAlnum = false;
    for(char c : s){
        unsigned char uc = (unsigned char)c;
        bool okChar = isalpha(uc) || isdigit(uc) || c == ' ' || string("-:'.,!?()+#").find(c) != string::npos;
        if (!okChar) return false;
        if (isalnum(uc)) hasAlnum = true;
    }
    return hasAlnum;
}
 
bool isValidAuthor(const string& s) {
    if(s.empty() || s.size() > 40 || s.size() < 2){
        return false;
    }
    bool hasAlpha = false;
    for (char c : s){
        unsigned char uc = (unsigned char)(c);
        bool okChar = isalpha(uc) || c == ' ' || c == '-' || c == '.' || c == '\'';
        if(!okChar){
            return false;
        }
        if(isalpha(uc)){
            hasAlpha = true;
        }
    }
    return hasAlpha;
}
 
bool isValidReaderName(const string& s){
    if(s.empty() || s.size() > 30 || s.size() < 2){
        return false;
    }
    bool hasAlpha = false;
    for (char c : s){
        unsigned char uc = (unsigned char)c;
        bool okChar = isalpha(uc) || c == ' ' || c == '-' || c == '\'';
        if(!okChar){
            return false;
        }
        if(isalpha(uc)){
            hasAlpha = true;
        }
    }
    return hasAlpha;
}
 
bool isValidQuery(const string& s){
    if(s.empty() || s.size() > 60){
        return false;
    }
    for (char c : s){
        unsigned char uc = (unsigned char)c;
        if(uc < 32 || uc > 126){
            return false;
        }
    }
    return true;
}
 
Book* findBookById(BookCatalog& catalog, int id){
    for (int i = 0; i < catalog.size; ++i){
        if(catalog.items[i].id == id){
            return &catalog.items[i];
        }
    }
    return nullptr;
}
 
void resizeCatalog(BookCatalog& catalog){
    int newCap = (catalog.capacity == 0) ? 4 : catalog.capacity * 2;
    Book* newArr = new Book[newCap];
    for(int i = 0; i < catalog.size; ++i){
        newArr[i] = catalog.items[i];
    }
    delete[] catalog.items;
    catalog.items = newArr;
    catalog.capacity = newCap;
}
 
void pushUndo(UndoStack& history, OperationType type, int bookId, const string& readerName, int issueDay, int returnDay, int finePaid){
    UndoNode* node = new UndoNode();
    node->type = type;
    node->bookId = bookId;
    node->readerName = readerName;
    node->issueDay = issueDay;
    node->returnDay = returnDay;
    node->finePaid = finePaid;
    node->next = history.top;
    history.top = node;
    history.size++;
}
 
void loanListAppend(LoanList& loans, int bookId, const string& readerName, int issueDay){
    LoanNode* node = new LoanNode();
    node->bookId = bookId;
    node->readerName = readerName;
    node->issueDay = issueDay;
    node->prev = loans.tail;
    node->next = nullptr;
    if(loans.tail != nullptr){
        loans.tail->next = node;
    }
    loans.tail = node;
    if(loans.head == nullptr){
        loans.head = node;
    }
    loans.size++;
}
 
void loanListRemove(LoanList& loans, LoanNode* node){ 
    if(node->prev != nullptr){
        node->prev->next = node->next;
    }
    else{
        loans.head = node->next;
    }
 
    if(node->next != nullptr){
        node->next->prev = node->prev;
    }
    else{
        loans.tail = node->prev;
    }
    loans.size--;
    delete node;
}
 
bool readLine(const string& prompt, string &line){
    return readInputLine(line, prompt);
}

void addBook(LibrarySystem& sys){
    string rawTitle;
    if (!readLine("Назва книги (латиницею): ", rawTitle)){
        return;
    }
    string title = trim(rawTitle);
    if (!isValidTitle(title)){
        cout << "Помилка: назва має бути латиницею, довжиною від 1 до 60 символів.\n";
        return;
    }
    string rawAuthor;
    if (!readLine("Автор (латиницею): ", rawAuthor)){
        return;
    }
    string author = trim(rawAuthor);
    if (!isValidAuthor(author)) {
        cout << "Помилка: ім'я автора має містити лише латинські літери, пробіли, '-', '.', \"'\" (2..40 символів).\n";
        return;
    }
    string rawYear;
    if (!readLine("Рік видання (1450-2026): ", rawYear)) {
        return;
    }
    bool ok = false;
    int year = parseStrictInt(rawYear, ok);
    if (!ok) {
        cout << "Помилка: рік видання має бути цілим числом.\n";
        return;
    }
    if (year < 1450 || year > 2026) {
        cout << "Помилка: рік видання має бути в межах від 1450 до 2026 включно.\n";
        return;
    }
 
    string rawCopies;
    if (!readLine("Кількість примірників: ", rawCopies)){
        return;
    }
    ok = false;
    int copies = parseStrictInt(rawCopies, ok);
    if (!ok || copies < 1 || copies > 1000){
        cout << "Помилка: кількість примірників має бути цілим числом від 1 до 1000.\n";
        return;
    }
 
    for (int i = 0; i < sys.catalog.size; ++i){
        Book& b = sys.catalog.items[i];
        if(toLower(b.title) == toLower(title) && toLower(b.author) == toLower(author) && b.year == year){
            if(b.totalCopies + copies > 100000){
                cout << "Помилка: перевищено максимально допустиму кількість примірників.\n";
                return;
            }
            b.totalCopies += copies;
            b.availableCopies += copies;
            cout << "Книга вже є в каталозі (ID " << b.id << "). Додано " << copies << " прим. Тепер вільних: " << b.availableCopies << "/" << b.totalCopies << ".\n";
            return;
        }
    }
 
    if(sys.catalog.size == sys.catalog.capacity){
        resizeCatalog(sys.catalog);
    }
    Book newBook;
    newBook.id = sys.catalog.nextId++;
    newBook.title = title;
    newBook.author = author;
    newBook.year = year;
    newBook.totalCopies = copies;
    newBook.availableCopies = copies;
    newBook.borrowCount = 0;
    sys.catalog.items[sys.catalog.size++] = newBook;
 
    cout << "Книгу додано: ID " << newBook.id << " | \"" << newBook.title << "\" (" << newBook.author << ", " << newBook.year << ") — примірників: " << copies << ".\n";
}
void printBooksHeader(){
    cout << "+------+----------------------------+----------------------+--------+-------------+--------+\n";
    cout << "| " << setw(4) << right << "ID" << " | " << setw(31) << left << "Назва" << " | " << setw(25) << left << "Автор" << " | " << setw(9) << right << "Рік"
    << " | " << setw(19) << right << "Вільні/Вс." << " | " << setw(11) << right << "Видач" << " |\n";
    cout << "+------+----------------------------+----------------------+--------+-------------+--------+\n";
}
void showAllBooks(const LibrarySystem& sys){
    if(sys.catalog.size == 0){
        cout << "Каталог порожній. Книг немає.\n";
        return;
    }
 
    printBooksHeader();
 
    long sumTotal = 0;
    long sumAvail = 0;
    for(int i = 0; i < sys.catalog.size; ++i){
        cout << sys.catalog.items[i] << "\n";
        sumTotal += sys.catalog.items[i].totalCopies;
        sumAvail += sys.catalog.items[i].availableCopies;
    }
    cout << "+------+----------------------------+----------------------+--------+-------------+--------+\n";
    cout << "Усього найменувань: " << sys.catalog.size << ", всього примірників: " << sumTotal << ", вільних: " << sumAvail << "\n";
}
 
void borrowBook(LibrarySystem& sys){
    if(sys.catalog.size == 0){
        cout << "Каталог порожній. Немає книг для видачі.\n";
        return;
    }
 
    string rawId;
    if(!readLine("ID книги: ", rawId)){
        return;
    }
    bool ok = false;
    int bookId = parseStrictInt(rawId, ok);
    if(!ok || bookId < 1){
        cout << "Помилка: ID книги має бути цілим додатним числом.\n";
        return;
    }
    Book* book = findBookById(sys.catalog, bookId);
    if(book == nullptr){
        cout << "Помилка: книгу з ID " << bookId << " не знайдено в каталозі.\n";
        return;
    }
 
    string rawReader;
    if(!readLine("Ім'я читача: ", rawReader)){
        return;
    }
    string readerName = trim(rawReader);
    if(!isValidReaderName(readerName)){
        cout << "Помилка: ім'я читача має бути латиницею без цифр (від 2 до 30 символів).\n";
        return;
    }
 
    string rawDay;
    if(!readLine("День видачі: ", rawDay)){
        return;
    }
    ok = false;
    int issueDay = parseStrictInt(rawDay, ok);
    if(!ok || issueDay < 1 || issueDay > 1000000){
        cout << "Помилка: номер дня має бути цілим числом від 1 до 1000000.\n";
        return;
    }
 
    if (book->availableCopies <= 0) {
        cout << "Відмова: немає вільних примірників книги ID " << book->id << " (\"" << book->title << "\").\n";
        return;
    }
 
    int activeCount = 0;
    for(LoanNode* node = sys.loans.head; node != nullptr; node = node->next){
        if (toLower(node->readerName) == toLower(readerName)) activeCount++;
    }
    if(activeCount >= 3){
        cout << "Відмова: читач " << readerName << " вже має максимум (3) книги на руках.\n";
        return;
    }
    book->availableCopies--;
    book->borrowCount++;
    loanListAppend(sys.loans, bookId, readerName, issueDay);
    pushUndo(sys.history, OperationType::BORROW, bookId, readerName, issueDay, 0, 0);
 
    cout << "Книгу ID " << book->id << " (\"" << book->title << "\") видано читачеві " << readerName << " у день " << issueDay << ". Повернути без штрафу до дня " << (issueDay + 14) << " включно. Залишилось вільних: "
         << book->availableCopies << "/" << book->totalCopies << ".\n";
}

// Прийом книги від читача
void returnBook(LibrarySystem& sys) {
    // Перевірка наявності активних позичок
    if (sys.loans.head == nullptr) {
        cout << "Активних позичок немає. Немає чого повертати.\n";
        return;
    }

    // Ввід та перевірка ID книги
    string rawId;
    if (!readLine("ID книги: ", rawId)) {
        return;
    }
    bool ok = false;
    int bookId = parseStrictInt(rawId, ok);
    if (!ok || bookId < 1) {
        cout << "Помилка: ID книги має бути цілим додатним числом.\n";
        return;
    }
    Book* book = findBookById(sys.catalog, bookId);
    if (book == nullptr) {
        cout << "Помилка: книгу з ID " << bookId << " не знайдено в каталозі.\n";
        return;
    }

    // Ввід та перевірка імені читача
    string rawReader;
    if (!readLine("Ім'я читача: ", rawReader)) {
        return;
    }
    string readerName = trim(rawReader);
    if (!isValidReaderName(readerName)) {
        cout << "Помилка: ім'я читача має бути латиницею без цифр (від 2 до 30 символів).\n";
        return;
    }

    // Ввід та перевірка дня повернення
    string rawDay;
    if (!readLine("День повернення: ", rawDay)) {
        return;
    }
    ok = false;
    int returnDay = parseStrictInt(rawDay, ok);
    if (!ok || returnDay < 1 || returnDay > 1000000) {
        cout << "Помилка: номер дня має бути цілим числом від 1 до 1000000.\n";
        return;
    }

    // Пошук позички читача
    LoanNode* bestNode = nullptr;
    string targetReader = toLower(readerName);
    for (LoanNode* node = sys.loans.head; node != nullptr; node = node->next) {
        if (node->bookId == bookId && toLower(node->readerName) == targetReader) {
            if (bestNode == nullptr || node->issueDay < bestNode->issueDay) {
                bestNode = node;
            }
        }
    }

    if (bestNode == nullptr) {
        cout << "Відмова: читач " << readerName << " не брав книгу ID "
             << book->id << " (\"" << book->title << "\").\n";
        return;
    }

   
    if (returnDay < bestNode->issueDay) {
        cout << "Помилка: день повернення (" << returnDay
             << ") не може бути меншим за день видачі (" << bestNode->issueDay << ").\n";
        return;
    }

    // Розрахунок прострочення та штрафу
    int overdue = returnDay - (bestNode->issueDay + 14);
    if (overdue < 0) {
        overdue = 0;
    }
    int fine = overdue * 2;

    
    int savedIssueDay = bestNode->issueDay;
    string savedReader = bestNode->readerName;

    loanListRemove(sys.loans, bestNode);
    book->availableCopies++;
    pushUndo(sys.history, OperationType::RETURN, bookId, savedReader, savedIssueDay, returnDay, fine);

    // Вивід результату повернення
    if (overdue == 0) {
        cout << "Книгу ID " << book->id << " (\"" << book->title << "\") повернуто читачем "
             << savedReader << " (видана в день " << savedIssueDay
             << ", повернута в день " << returnDay << "). Повернуто вчасно. Штраф: 0 грн.\n";
    } else {
        cout << "Книгу ID " << book->id << " (\"" << book->title << "\") повернуто читачем "
             << savedReader << " (видана в день " << savedIssueDay
             << ", повернута в день " << returnDay << "). Прострочення: "
             << overdue << " дн. Штраф: " << fine << " грн.\n";
    }
}


// Штраф за одну книгу
int calcSingleFine(int issueDay, int targetDay) {
    int overdue = targetDay - (issueDay + 14);
    return (overdue > 0) ? (overdue * 2) : 0;
}

// Рекурсивний підрахунок суми штрафів
int calculateTotalFineRecursive(const LoanNode* node, int currentDay) {
    if (node == nullptr) {
        return 0;
    }
    return calcSingleFine(node->issueDay, currentDay)
         + calculateTotalFineRecursive(node->next, currentDay);
}

// Боржники на заданий день
void showDebtors(const LibrarySystem& sys) {
    // Читаємо і перевіряємо день
    string rawDay;
    if (!readLine("День для перевірки боржників: ", rawDay)) {
        return;
    }
    bool ok = false;
    int currentDay = parseStrictInt(rawDay, ok);
    if (!ok || currentDay < 1 || currentDay > 1000000) {
        cout << "Помилка: номер дня має бути цілим числом від 1 до 1000000.\n";
        return;
    }

    // Рахуємо загальний штраф
    int totalFine = calculateTotalFineRecursive(sys.loans.head, currentDay);

    if (sys.loans.head == nullptr || totalFine == 0) {
        cout << "На день " << currentDay << " боржників немає.\n";
        return;
    }

    // Шапка таблиці
    cout << "+------------------+------+----------------------------+--------+------------+-----------+\n";
    cout << "| " << setw(21) << left << "Читач"
         << " | " << setw(4) << right << "ID"
         << " | " << setw(36) << left << "Назва книги"
         << " | " << setw(12) << right << "Видано"
         << " | " << setw(18) << left << "Простроч."
         << " | " << setw(14) << right << "Штраф" << " |\n";
    cout << "+------------------+------+----------------------------+--------+------------+-----------+\n";

    // Виводимо боржників
    for (const LoanNode* node = sys.loans.head; node != nullptr; node = node->next) {
        int overdue = currentDay - (node->issueDay + 14);
        if (overdue > 0) {
            int fine = calcSingleFine(node->issueDay, currentDay);

            // Шукаємо назву книги
            string title = "(Unknown)";
            for (int i = 0; i < sys.catalog.size; ++i) {
                if (sys.catalog.items[i].id == node->bookId) {
                    title = sys.catalog.items[i].title;
                    break;
                }
            }
            if (title.size() > 26) {
                title = title.substr(0, 23) + "...";
            }

            string reader = node->readerName;
            if (reader.size() > 16) {
                reader = reader.substr(0, 13) + "...";
            }

            cout << "| " << setw(16) << left << reader
                << " | " << setw(4) << right << node->bookId
                << " | " << setw(26) << left << title
                << " | " << setw(6) << right << node->issueDay
                << " | " << setw(6) << right << overdue << " дн."
                << " | " << setw(5) << right << fine << " грн" << " |\n";
        }
    }

    cout << "+------------------+------+----------------------------+--------+------------+-----------+\n";
    cout << "Загальна сума штрафів на день " << currentDay << ": " << totalFine << " грн\n";
}
void searchBooks(const LibrarySystem& sys){
    if(sys.catalog.size == 0) {
        cout << "Каталог порожній. Немає серед чого шукати.\n";
        return;
    }
 
    string rawQuery;
    if(!readLine("Пошуковий запит: ", rawQuery)){
        return;
    }
    string query = trim(rawQuery);
    if(!isValidQuery(query)){
        cout << "Помилка: пошуковий запит має бути непорожнім рядком латиницею (1..60 символів).\n";
        return;
    }
 
    string q = toLower(query);
    int count = 0;
 
    for(int i = 0; i < sys.catalog.size; ++i){
        const Book& b = sys.catalog.items[i];
        if(toLower(b.title).find(q) != string::npos || toLower(b.author).find(q) != string::npos) {
            if(count == 0){
                printBooksHeader();
            }
            cout << b << "\n";
            count++;
        }
    }
 
    if(count > 0){
        cout << "+------+----------------------------+----------------------+--------+-------------+--------+\n";
        cout << "Знайдено книг: " << count << "\n";
    } 
    else{
        cout << "За запитом \"" << query << "\" книг не знайдено.\n";
    }
}
 

void showMostPopular(const LibrarySystem& sys){
    if(sys.catalog.size == 0){
        cout << "Каталог порожній. Книг немає.\n";
        return;
    }

    int maxBorrows = 0;
    for(int i = 0; i < sys.catalog.size; ++i){
        if(sys.catalog.items[i].borrowCount > maxBorrows){
            maxBorrows = sys.catalog.items[i].borrowCount;
        }
    }
    if(maxBorrows == 0){
        cout << "Жодну книгу з поточного каталогу ще не видавали.\n";
        return;
    }

    int winners = 0;
    for(int i = 0; i < sys.catalog.size; ++i){
        if(sys.catalog.items[i].borrowCount == maxBorrows) winners++;
    }

    if(winners == 1){
        cout << "Найпопулярніша книга (видач: " << maxBorrows << "):\n";
    } else {
        cout << "Найпопулярніші книги (видач: " << maxBorrows << "):\n";
    }
    for(int i = 0; i < sys.catalog.size; ++i){
        const Book& b = sys.catalog.items[i];
        if(b.borrowCount == maxBorrows){
            cout << "  ID " << b.id << " | \"" << b.title << "\" — " << b.author
                 << " (" << b.year << ") | Видач: " << b.borrowCount << "\n";
        }
    }
}

void swapBooks(Book& a, Book& b){
    Book tmp = a;
    a = b;
    b = tmp;
}

bool bookComesBefore(const Book& a, const Book& b){
    return (a.year < b.year) || (a.year == b.year && a.id < b.id);
}

void sortBooksByYear(LibrarySystem& sys){
    if(sys.catalog.size == 0){
        cout << "Каталог порожній. Немає чого сортувати.\n";
        return;
    }

    // Insertion Sort 
    for(int i = 1; i < sys.catalog.size; ++i){
        int j = i;
        while(j > 0 && bookComesBefore(sys.catalog.items[j], sys.catalog.items[j - 1])){
            swapBooks(sys.catalog.items[j], sys.catalog.items[j - 1]);
            --j;
        }
    }

    cout << "Каталог відсортовано за роком видання (від найстаршої до найновішої):\n";
    showAllBooks(sys);
}

void deleteBook(LibrarySystem& sys){
    if(sys.catalog.size == 0){
        cout << "Каталог порожній. Немає книг для видалення.\n";
        return;
    }

    string rawId;
    if(!readLine("ID книги: ", rawId)){
        return;
    }
    bool ok = false;
    int bookId = parseStrictInt(rawId, ok);
    if(!ok || bookId < 1){
        cout << "Помилка: ID книги має бути цілим додатним числом.\n";
        return;
    }

    int idx = -1;
    for(int i = 0; i < sys.catalog.size; ++i){
        if(sys.catalog.items[i].id == bookId){
            idx = i;
            break;
        }
    }
    if(idx == -1){
        cout << "Помилка: книгу з ID " << bookId << " не знайдено в каталозі.\n";
        return;
    }

    int issued = sys.catalog.items[idx].totalCopies - sys.catalog.items[idx].availableCopies;
    if(issued > 0){
        cout << "Відмова: неможливо видалити книгу ID " << bookId << " (\"" << sys.catalog.items[idx].title
        << "\") — " << issued << " прим. зараз у читачів.\n";
        return;
    }

    string title = sys.catalog.items[idx].title;
    for(int i = idx; i < sys.catalog.size - 1; ++i){
        sys.catalog.items[i] = sys.catalog.items[i + 1];
    }
    sys.catalog.size--;

    cout << "Книгу ID " << bookId << " (\"" << title << "\") видалено з каталогу разом з її статистикою видач.\n";
}


void undoLastOperation(LibrarySystem& sys){
    if(sys.history.top == nullptr){
        cout << "Історія операцій порожня. Немає чого скасовувати.\n";
        return;
    }

    UndoNode op = *sys.history.top;
    UndoNode* old = sys.history.top;
    sys.history.top = old->next;
    delete old;
    sys.history.size--;

    Book* book = findBookById(sys.catalog, op.bookId);

    if(op.type == OperationType::BORROW){
        if(book == nullptr){
            cout << "Скасування неможливе: книгу ID " << op.bookId
                 << " уже видалено з каталогу. Запис знято з історії.\n";
            return;
        }
        
        string reader = toLower(op.readerName);
        LoanNode* target = nullptr;
        for(LoanNode* node = sys.loans.tail; node != nullptr; node = node->prev){
            if(node->bookId == op.bookId && toLower(node->readerName) == reader && node->issueDay == op.issueDay){
                target = node;
                break;
            }
        }
        if(target != nullptr){
            loanListRemove(sys.loans, target);
        }
        book->availableCopies++;
        book->borrowCount--;
        cout << "Скасовано видачу: книгу ID " << op.bookId << " (\"" << book->title
        << "\") повернуто в каталог від читача " << op.readerName << " (день видачі " << op.issueDay
        << "). Залишилось операцій в історії: " << sys.history.size << ".\n";
    }
    else { 
        if(book == nullptr){
            cout << "Скасування неможливе: книгу ID " << op.bookId<< " уже видалено з каталогу. Запис знято з історії.\n";
            return;
        }
        if(book->availableCopies > 0){
            book->availableCopies--; 
            loanListAppend(sys.loans, op.bookId, op.readerName, op.issueDay);
            cout << "Скасовано повернення: книга ID " << op.bookId << " (\"" << book->title
            << "\") знову числиться за читачем " << op.readerName << " (оригінальний день видачі "
            << op.issueDay << "). Залишилось операцій в історії: " << sys.history.size << ".\n";
        }else {
            cout << "Скасування неможливе: немає вільних примірників книги ID " << op.bookId
            << " для відновлення позички. Запис знято з історії.\n";
        }
    }
}

void freeLibrary(LibrarySystem& sys) {
    delete[] sys.catalog.items;
    sys.catalog.items = nullptr;
    sys.catalog.size = 0;
    sys.catalog.capacity = 0;
 
    LoanNode* ln = sys.loans.head;
    while(ln != nullptr){
        LoanNode* next = ln->next;
        delete ln;
        ln = next;
    }
    sys.loans.head = sys.loans.tail = nullptr;
    sys.loans.size = 0;
 
    UndoNode* un = sys.history.top;
    while (un != nullptr){
        UndoNode* next = un->next;
        delete un;
        un = next;
    }
    sys.history.top = nullptr;
    sys.history.size = 0;
    cout << "Роботу завершено. До побачення!\n";
}

void showMenu(){
    cout << "================ DORM LIBRARY ================\n";
    cout << "1. Додати книгу\n";
    cout << "2. Показати всі книги\n";
    cout << "3. Знайти книгу(назва/автор)\n";
    cout << "4. Видати книгу читачеві\n";
    cout << "5. Прийняти книгу(повернення)\n";
    cout << "6. Боржники за заданий день\n";
    cout << "7. Найпопулярніша книга\n";
    cout << "8. Відсортувати книги за роком\n";
    cout << "9. Видалити книгу\n";
    cout << "10. Скасувати останню операцію\n";
    cout << "0. Вийти\n";
    cout << "==============================================\n";
    cout << "Ваш вибір: ";
}

int main(){
    LibrarySystem sys;
    bool running = true;
 
    while (running){
        showMenu();

        string line;
        if(!readInputLine(line, "Ваш вибір: ")){
            cout << "\n";
            running = false;
            continue;
        }
 
        bool ok = false;
        int choice = parseStrictInt(line, ok);
        if(!ok){
            cout << "Помилка: введіть ціле число від 0 до 10.\n";
            continue;
        }
        if(choice < 0 || choice > 10){
            cout << "Помилка: пункту " << choice << " немає в меню. Оберіть від 0 до 10.\n";
            continue;
        }
 
        switch (choice){
            case 1: addBook(sys); break;
            case 2: showAllBooks(sys); break;
            case 3: searchBooks(sys); break;
            case 4: borrowBook(sys); break;
            case 5: returnBook(sys); break;
            case 6: showDebtors(sys); break;
            case 7: showMostPopular(sys); break;
            case 8: sortBooksByYear(sys); break;
            case 9: deleteBook(sys); break;
            case 10: undoLastOperation(sys); break;
            case 0:
                running = false;
                break;
        }
    }
    freeLibrary(sys);
    return 0;
}
