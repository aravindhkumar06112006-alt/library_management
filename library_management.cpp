/*
 * ============================================================
 *  LIBRARY MANAGEMENT SYSTEM
 *  Language : C++17
 *  Author   : Aravindh Kumar M  |  Reg: 25SC045
 *  Dept     : CSE (Cybersecurity), SKCET
 * ============================================================
 *
 *  Features
 *  --------
 *  1. Add / Remove Books
 *  2. Register / Remove Members
 *  3. Issue Book  (with due-date tracking – 14 days)
 *  4. Return Book (with fine calculation – ₹2/day overdue)
 *  5. Search by Title or Author
 *  6. View All Books / Members / Borrow Records
 */

#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>
#include <ctime>
#include <sstream>
#include <limits>

using namespace std;

// ─── Utility ──────────────────────────────────────────────────────────────────

string currentDate() {
    time_t t = time(nullptr);
    tm* lt  = localtime(&t);
    char buf[11];
    strftime(buf, sizeof(buf), "%Y-%m-%d", lt);
    return string(buf);
}

// Returns days between two "YYYY-MM-DD" strings (to - from)
int daysBetween(const string& from, const string& to) {
    auto toTm = [](const string& s) -> time_t {
        tm t{};
        sscanf(s.c_str(), "%d-%d-%d", &t.tm_year, &t.tm_mon, &t.tm_mday);
        t.tm_year -= 1900; t.tm_mon -= 1;
        return mktime(&t);
    };
    double diff = difftime(toTm(to), toTm(from));
    return static_cast<int>(diff / 86400.0);
}

string addDays(const string& date, int days) {
    tm t{};
    sscanf(date.c_str(), "%d-%d-%d", &t.tm_year, &t.tm_mon, &t.tm_mday);
    t.tm_year -= 1900; t.tm_mon -= 1;
    t.tm_mday += days;
    mktime(&t);
    char buf[11];
    strftime(buf, sizeof(buf), "%Y-%m-%d", &t);
    return string(buf);
}

void clearInput() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

string toLower(const string& s) {
    string r = s;
    transform(r.begin(), r.end(), r.begin(), ::tolower);
    return r;
}

bool contains(const string& haystack, const string& needle) {
    return toLower(haystack).find(toLower(needle)) != string::npos;
}

void printLine(char c = '-', int w = 60) {
    cout << string(w, c) << "\n";
}

// ─── Book Class ───────────────────────────────────────────────────────────────

class Book {
public:
    int    id;
    string title;
    string author;
    string isbn;
    string genre;
    int    totalCopies;
    int    availableCopies;

    Book(int id, const string& title, const string& author,
         const string& isbn,  const string& genre, int copies)
        : id(id), title(title), author(author), isbn(isbn),
          genre(genre), totalCopies(copies), availableCopies(copies) {}

    void display() const {
        cout << left
             << setw(5)  << id
             << setw(28) << title.substr(0, 26)
             << setw(18) << author.substr(0, 16)
             << setw(10) << availableCopies
             << "/" << totalCopies << "\n";
    }

    void displayDetail() const {
        printLine();
        cout << "  Book ID       : " << id          << "\n"
             << "  Title         : " << title        << "\n"
             << "  Author        : " << author       << "\n"
             << "  ISBN          : " << isbn         << "\n"
             << "  Genre         : " << genre        << "\n"
             << "  Copies        : " << availableCopies
             << " available / " << totalCopies << " total\n";
        printLine();
    }
};

// ─── Member Class ─────────────────────────────────────────────────────────────

class Member {
public:
    int    id;
    string name;
    string email;
    string phone;
    int    booksIssued;   // current count
    static const int MAX_BOOKS = 3;

    Member(int id, const string& name, const string& email, const string& phone)
        : id(id), name(name), email(email), phone(phone), booksIssued(0) {}

    void display() const {
        cout << left
             << setw(6)  << id
             << setw(22) << name.substr(0, 20)
             << setw(28) << email.substr(0, 26)
             << setw(6)  << booksIssued << "/" << MAX_BOOKS << "\n";
    }

    void displayDetail() const {
        printLine();
        cout << "  Member ID     : " << id           << "\n"
             << "  Name          : " << name          << "\n"
             << "  Email         : " << email         << "\n"
             << "  Phone         : " << phone         << "\n"
             << "  Books Issued  : " << booksIssued
             << " / " << MAX_BOOKS << "\n";
        printLine();
    }
};

// ─── BorrowRecord Class ───────────────────────────────────────────────────────

class BorrowRecord {
public:
    int    recordId;
    int    bookId;
    int    memberId;
    string bookTitle;
    string memberName;
    string issueDate;
    string dueDate;
    string returnDate;   // empty if not returned
    double fine;
    bool   returned;

    static const int LOAN_DAYS  = 14;
    static const int FINE_RATE  = 2;   // ₹ per day

    BorrowRecord(int rid, int bid, int mid,
                 const string& bt, const string& mn,
                 const string& issue)
        : recordId(rid), bookId(bid), memberId(mid),
          bookTitle(bt), memberName(mn),
          issueDate(issue), dueDate(addDays(issue, LOAN_DAYS)),
          returnDate(""), fine(0.0), returned(false) {}

    double calculateFine(const string& retDate) const {
        int overdue = daysBetween(dueDate, retDate);
        return (overdue > 0) ? overdue * FINE_RATE : 0.0;
    }

    void display() const {
        string status = returned ? "Returned" : "Issued";
        cout << left
             << setw(5)  << recordId
             << setw(22) << bookTitle.substr(0, 20)
             << setw(18) << memberName.substr(0, 16)
             << setw(12) << issueDate
             << setw(12) << dueDate
             << setw(10) << status;
        if (returned && fine > 0)
            cout << "  Fine: Rs." << fine;
        cout << "\n";
    }
};

// ─── Library Class ────────────────────────────────────────────────────────────

class Library {
private:
    vector<Book>         books;
    vector<Member>       members;
    vector<BorrowRecord> records;

    int nextBookId   = 1001;
    int nextMemberId = 2001;
    int nextRecordId = 3001;

    // ── Lookup helpers ────────────────────────────────────────────────────────
    Book* findBook(int id) {
        for (auto& b : books)
            if (b.id == id) return &b;
        return nullptr;
    }

    Member* findMember(int id) {
        for (auto& m : members)
            if (m.id == id) return &m;
        return nullptr;
    }

    BorrowRecord* findActiveRecord(int bookId, int memberId) {
        for (auto& r : records)
            if (r.bookId == bookId && r.memberId == memberId && !r.returned)
                return &r;
        return nullptr;
    }

public:
    // ── 1. ADD BOOK ───────────────────────────────────────────────────────────
    void addBook() {
        cout << "\n  ── Add New Book ──\n";
        string title, author, isbn, genre;
        int copies;
        clearInput();
        cout << "  Title   : "; getline(cin, title);
        cout << "  Author  : "; getline(cin, author);
        cout << "  ISBN    : "; getline(cin, isbn);
        cout << "  Genre   : "; getline(cin, genre);
        cout << "  Copies  : "; cin >> copies; clearInput();

        books.emplace_back(nextBookId++, title, author, isbn, genre, copies);
        cout << "\n  [✓] Book added with ID " << (nextBookId - 1) << "\n";
    }

    // ── 2. REMOVE BOOK ────────────────────────────────────────────────────────
    void removeBook() {
        int id;
        cout << "\n  Book ID to remove: "; cin >> id;
        auto it = remove_if(books.begin(), books.end(),
                            [id](const Book& b){ return b.id == id; });
        if (it == books.end()) { cout << "  [!] Book not found.\n"; return; }
        books.erase(it, books.end());
        cout << "  [✓] Book removed.\n";
    }

    // ── 3. REGISTER MEMBER ────────────────────────────────────────────────────
    void addMember() {
        cout << "\n  ── Register New Member ──\n";
        string name, email, phone;
        clearInput();
        cout << "  Name    : "; getline(cin, name);
        cout << "  Email   : "; getline(cin, email);
        cout << "  Phone   : "; getline(cin, phone);

        members.emplace_back(nextMemberId++, name, email, phone);
        cout << "\n  [✓] Member registered with ID " << (nextMemberId - 1) << "\n";
    }

    // ── 4. REMOVE MEMBER ─────────────────────────────────────────────────────
    void removeMember() {
        int id;
        cout << "\n  Member ID to remove: "; cin >> id;
        auto it = remove_if(members.begin(), members.end(),
                            [id](const Member& m){ return m.id == id; });
        if (it == members.end()) { cout << "  [!] Member not found.\n"; return; }
        members.erase(it, members.end());
        cout << "  [✓] Member removed.\n";
    }

    // ── 5. ISSUE BOOK ─────────────────────────────────────────────────────────
    void issueBook() {
        int bid, mid;
        cout << "\n  Book ID   : "; cin >> bid;
        cout << "  Member ID : "; cin >> mid;

        Book*   book   = findBook(bid);
        Member* member = findMember(mid);

        if (!book)   { cout << "  [!] Book not found.\n";   return; }
        if (!member) { cout << "  [!] Member not found.\n"; return; }
        if (book->availableCopies <= 0) {
            cout << "  [!] No copies available right now.\n"; return;
        }
        if (member->booksIssued >= Member::MAX_BOOKS) {
            cout << "  [!] Member has reached the maximum borrow limit ("
                 << Member::MAX_BOOKS << " books).\n";
            return;
        }
        if (findActiveRecord(bid, mid)) {
            cout << "  [!] This member already has this book issued.\n"; return;
        }

        string today = currentDate();
        records.emplace_back(nextRecordId++, bid, mid,
                             book->title, member->name, today);
        book->availableCopies--;
        member->booksIssued++;

        BorrowRecord& r = records.back();
        cout << "\n  [✓] Book issued successfully!\n"
             << "      Issue Date : " << r.issueDate << "\n"
             << "      Due Date   : " << r.dueDate   << "\n"
             << "      Record ID  : " << r.recordId  << "\n";
    }

    // ── 6. RETURN BOOK ────────────────────────────────────────────────────────
    void returnBook() {
        int bid, mid;
        cout << "\n  Book ID   : "; cin >> bid;
        cout << "  Member ID : "; cin >> mid;

        Book*         book   = findBook(bid);
        Member*       member = findMember(mid);
        BorrowRecord* rec    = findActiveRecord(bid, mid);

        if (!book || !member || !rec) {
            cout << "  [!] No active borrow record found for this combination.\n";
            return;
        }

        string today = currentDate();
        rec->returnDate = today;
        rec->fine       = rec->calculateFine(today);
        rec->returned   = true;

        book->availableCopies++;
        member->booksIssued--;

        cout << "\n  [✓] Book returned successfully!\n"
             << "      Return Date : " << today << "\n";
        if (rec->fine > 0)
            cout << "      Overdue Fine: Rs." << fixed << setprecision(2)
                 << rec->fine << " (please pay at the counter)\n";
        else
            cout << "      No overdue fine. Returned on time!\n";
    }

    // ── 7. SEARCH ─────────────────────────────────────────────────────────────
    void searchBooks() {
        int choice;
        cout << "\n  Search by:  1) Title   2) Author\n  Choice: ";
        cin >> choice; clearInput();
        string query;
        cout << "  Enter search term: "; getline(cin, query);

        bool found = false;
        printLine();
        cout << left
             << setw(5)  << "ID"
             << setw(28) << "Title"
             << setw(18) << "Author"
             << "Available/Total\n";
        printLine();

        for (const auto& b : books) {
            bool match = (choice == 1) ? contains(b.title,  query)
                                        : contains(b.author, query);
            if (match) { b.display(); found = true; }
        }
        if (!found) cout << "  No books found for \"" << query << "\".\n";
        printLine();
    }

    // ── 8. VIEW ALL BOOKS ─────────────────────────────────────────────────────
    void viewAllBooks() const {
        cout << "\n  ══ All Books ══\n";
        printLine();
        cout << left
             << setw(5)  << "ID"
             << setw(28) << "Title"
             << setw(18) << "Author"
             << "Available/Total\n";
        printLine();
        if (books.empty()) { cout << "  No books in library.\n"; }
        else for (const auto& b : books) b.display();
        printLine();
    }

    // ── 9. VIEW ALL MEMBERS ───────────────────────────────────────────────────
    void viewAllMembers() const {
        cout << "\n  ══ All Members ══\n";
        printLine();
        cout << left
             << setw(6)  << "ID"
             << setw(22) << "Name"
             << setw(28) << "Email"
             << "Issued\n";
        printLine();
        if (members.empty()) { cout << "  No members registered.\n"; }
        else for (const auto& m : members) m.display();
        printLine();
    }

    // ── 10. VIEW BORROW RECORDS ───────────────────────────────────────────────
    void viewRecords(bool activeOnly = false) const {
        cout << "\n  ══ Borrow Records" << (activeOnly ? " (Active)" : "") << " ══\n";
        printLine('=', 80);
        cout << left
             << setw(5)  << "RID"
             << setw(22) << "Book"
             << setw(18) << "Member"
             << setw(12) << "Issue"
             << setw(12) << "Due"
             << "Status\n";
        printLine('=', 80);
        bool any = false;
        for (const auto& r : records) {
            if (activeOnly && r.returned) continue;
            r.display();
            any = true;
        }
        if (!any) cout << "  No records found.\n";
        printLine('=', 80);
    }

    // ── 11. BOOK DETAIL ───────────────────────────────────────────────────────
    void bookDetail() {
        int id;
        cout << "\n  Book ID: "; cin >> id;
        Book* b = findBook(id);
        if (b) b->displayDetail();
        else   cout << "  [!] Book not found.\n";
    }

    // ── 12. MEMBER DETAIL ─────────────────────────────────────────────────────
    void memberDetail() {
        int id;
        cout << "\n  Member ID: "; cin >> id;
        Member* m = findMember(id);
        if (m) m->displayDetail();
        else   cout << "  [!] Member not found.\n";
    }

    // ── Seed sample data ─────────────────────────────────────────────────────
    void loadSampleData() {
        books.emplace_back(nextBookId++, "Clean Code",
                           "Robert C. Martin", "978-0132350884", "Programming", 3);
        books.emplace_back(nextBookId++, "The Pragmatic Programmer",
                           "David Thomas",     "978-0135957059", "Programming", 2);
        books.emplace_back(nextBookId++, "Introduction to Algorithms",
                           "Thomas H. Cormen", "978-0262033848", "CS Theory",   4);
        books.emplace_back(nextBookId++, "Computer Networks",
                           "Andrew Tanenbaum", "978-0132126953", "Networking",  2);
        books.emplace_back(nextBookId++, "The Web Application Hacker's Handbook",
                           "Dafydd Stuttard",  "978-1118026472", "Security",    1);

        members.emplace_back(nextMemberId++, "Aravindh Kumar M",
                             "aravindh@skcet.ac.in", "9876543210");
        members.emplace_back(nextMemberId++, "Priya Dharshini R",
                             "priya@skcet.ac.in",    "9876543211");
        members.emplace_back(nextMemberId++, "Karthik Selvan B",
                             "karthik@skcet.ac.in",  "9876543212");

        cout << "  [i] Sample data loaded (5 books, 3 members).\n";
    }
};

// ─── Main ─────────────────────────────────────────────────────────────────────

void printBanner() {
    printLine('=', 60);
    cout << "      ██████  LIBRARY MANAGEMENT SYSTEM\n"
         << "      SKCET   CSE (Cybersecurity)  |  25SC045\n";
    printLine('=', 60);
}

void printMenu() {
    cout << "\n  ┌─── MAIN MENU ─────────────────────────────┐\n"
         << "  │  BOOKS                                    │\n"
         << "  │    1. Add Book          2. Remove Book    │\n"
         << "  │    3. View All Books    4. Book Detail    │\n"
         << "  │    5. Search Books                        │\n"
         << "  │  MEMBERS                                  │\n"
         << "  │    6. Register Member   7. Remove Member  │\n"
         << "  │    8. View All Members  9. Member Detail  │\n"
         << "  │  TRANSACTIONS                             │\n"
         << "  │   10. Issue Book       11. Return Book    │\n"
         << "  │   12. All Records     13. Active Records  │\n"
         << "  │    0. Exit                                │\n"
         << "  └───────────────────────────────────────────┘\n"
         << "  Choice: ";
}

int main() {
    Library lib;
    printBanner();
    cout << "\n  Load sample data? (y/n): ";
    char c; cin >> c;
    if (c == 'y' || c == 'Y') lib.loadSampleData();

    int choice;
    do {
        printMenu();
        if (!(cin >> choice)) { clearInput(); continue; }

        switch (choice) {
            case  1: lib.addBook();            break;
            case  2: lib.removeBook();         break;
            case  3: lib.viewAllBooks();       break;
            case  4: lib.bookDetail();         break;
            case  5: lib.searchBooks();        break;
            case  6: lib.addMember();          break;
            case  7: lib.removeMember();       break;
            case  8: lib.viewAllMembers();     break;
            case  9: lib.memberDetail();       break;
            case 10: lib.issueBook();          break;
            case 11: lib.returnBook();         break;
            case 12: lib.viewRecords(false);   break;
            case 13: lib.viewRecords(true);    break;
            case  0: cout << "\n  Goodbye! 📚\n"; break;
            default: cout << "  [!] Invalid choice.\n";
        }
    } while (choice != 0);

    return 0;
}
