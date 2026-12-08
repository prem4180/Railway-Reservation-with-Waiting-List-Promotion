/*
 * Railway Reservation with Waiting-List Promotion
 * Domain  : Railway Reservation
 * Concepts: Classes & Objects, Constructors, Static Members, Array of Objects,
 *           Exception Handling, File Handling
 *
 * Build : g++ -std=c++11 railway_reservation.cpp -o railway
 * Run   : ./railway          (menu)   |   ./railway demo   (automatic demo)
 */
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <iomanip>
#include <ctime>
#include <cctype>
using namespace std;

const int MAX_SEATS = 10;   // upper bound for the arrays of objects
const int MAX_WL    = 10;

/* ---------------- Custom exception ---------------- */
class BookingException : public exception {
    string msg;
public:
    explicit BookingException(const string& m) : msg(m) {}
    const char* what() const noexcept override { return msg.c_str(); }
};

/* ---------------- File handling: transaction log ---------------- */
class Logger {
    static const string FILE_NAME;
public:
    static void log(const string& text) {
        ofstream out(FILE_NAME.c_str(), ios::app);
        if (!out) throw BookingException("Cannot open transaction log file");
        time_t now = time(0);
        char buf[32];
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&now));
        out << "[" << buf << "] " << text << "\n";
    }
    static void show() {
        ifstream in(FILE_NAME.c_str());
        if (!in) { cout << "No transactions logged yet.\n"; return; }
        string line;
        cout << "\n--- Transaction Log (" << FILE_NAME << ") ---\n";
        while (getline(in, line)) cout << line << "\n";
    }
};
const string Logger::FILE_NAME = "transactions.log";

/* ---------------- Passenger ---------------- */
class Passenger {
    string name;
    int age;
    char gender;
public:
    Passenger() : name(""), age(0), gender('M') {}
    Passenger(const string& n, int a, char g) : name(n), age(a), gender(toupper(g)) {
        if (name.empty())
            throw BookingException("Passenger name cannot be empty");
        if (age < 1 || age > 120)
            throw BookingException("Invalid age: " + to_string(age) + " (allowed 1-120)");
        if (gender != 'M' && gender != 'F' && gender != 'O')
            throw BookingException("Invalid gender (use M/F/O)");
    }
    string getName() const { return name; }
    int getAge() const { return age; }
    char getGender() const { return gender; }
};

/* ---------------- Ticket (static PNR counter) ---------------- */
class Ticket {
    static int pnrCounter;          // static member: shared by all tickets
    int pnr;
    Passenger passenger;
    string cls;
    int seatNo;                     // 0 => waiting list
public:
    Ticket() : pnr(0), cls(""), seatNo(0) {}
    Ticket(const Passenger& p, const string& c) : pnr(++pnrCounter), passenger(p), cls(c), seatNo(0) {}
    static int lastPNR() { return pnrCounter; }
    int getPNR() const { return pnr; }
    const Passenger& getPassenger() const { return passenger; }
    string getClass() const { return cls; }
    int getSeat() const { return seatNo; }
    void setSeat(int s) { seatNo = s; }
    bool isConfirmed() const { return seatNo > 0; }
};
int Ticket::pnrCounter = 1000000;

/* ---------------- One coach class (SL / 3A / 2A) ---------------- */
class TrainClass {
    string code;
    int capacity, wlCapacity;
    Ticket confirmed[MAX_SEATS];    // array of objects
    int confCount;
    Ticket waiting[MAX_WL];         // array of objects
    int waitCount;
    bool seatUsed[MAX_SEATS + 1];

    int firstFreeSeat() const {
        for (int s = 1; s <= capacity; s++) if (!seatUsed[s]) return s;
        return 0;
    }
public:
    TrainClass() : code(""), capacity(0), wlCapacity(0), confCount(0), waitCount(0) {
        for (int i = 0; i <= MAX_SEATS; i++) seatUsed[i] = false;
    }
    TrainClass(const string& c, int cap, int wl) : TrainClass() {
        if (cap < 1 || cap > MAX_SEATS || wl < 0 || wl > MAX_WL)
            throw BookingException("Invalid capacity for class " + c);
        code = c; capacity = cap; wlCapacity = wl;
    }
    string getCode() const { return code; }
    int seatsLeft() const { return capacity - confCount; }
    int wlLeft() const { return wlCapacity - waitCount; }

    // Book one passenger: confirmed if seat free, else waiting list, else exception
    Ticket book(const Passenger& p) {
        if (seatsLeft() > 0) {
            Ticket t(p, code);
            int s = firstFreeSeat();
            t.setSeat(s);
            seatUsed[s] = true;
            confirmed[confCount++] = t;
            return t;
        }
        if (wlLeft() > 0) {
            Ticket t(p, code);
            waiting[waitCount++] = t;
            return t;
        }
        throw BookingException("Over-booking: class " + code + " and its waiting list are full");
    }

    // Cancel by PNR. Returns true if a waiting passenger was promoted (stored in 'promoted').
    bool cancel(int pnr, Ticket& cancelled, Ticket& promoted) {
        for (int i = 0; i < confCount; i++) {
            if (confirmed[i].getPNR() == pnr) {
                cancelled = confirmed[i];
                int freedSeat = cancelled.getSeat();
                for (int j = i; j < confCount - 1; j++) confirmed[j] = confirmed[j + 1];
                confCount--;
                seatUsed[freedSeat] = false;
                if (waitCount > 0) {                       // promote first in waiting list
                    promoted = waiting[0];
                    for (int j = 0; j < waitCount - 1; j++) waiting[j] = waiting[j + 1];
                    waitCount--;
                    promoted.setSeat(freedSeat);
                    seatUsed[freedSeat] = true;
                    confirmed[confCount++] = promoted;
                    return true;
                }
                return false;
            }
        }
        for (int i = 0; i < waitCount; i++) {              // cancelling a waiting ticket
            if (waiting[i].getPNR() == pnr) {
                cancelled = waiting[i];
                for (int j = i; j < waitCount - 1; j++) waiting[j] = waiting[j + 1];
                waitCount--;
                return false;
            }
        }
        throw BookingException("PNR " + to_string(pnr) + " not found in class " + code);
    }

    bool hasPNR(int pnr) const {
        for (int i = 0; i < confCount; i++) if (confirmed[i].getPNR() == pnr) return true;
        for (int i = 0; i < waitCount; i++) if (waiting[i].getPNR() == pnr) return true;
        return false;
    }

    void printChart() const {
        cout << "\n  Class " << code << "  (Seats: " << confCount << "/" << capacity
             << " booked, Waiting: " << waitCount << "/" << wlCapacity << ")\n";
        cout << "  " << string(62, '-') << "\n";
        cout << "  " << left << setw(8) << "Seat" << setw(10) << "PNR" << setw(20) << "Name"
             << setw(6) << "Age" << setw(5) << "Sex" << "Status\n";
        cout << "  " << string(62, '-') << "\n";
        for (int s = 1; s <= capacity; s++) {
            bool found = false;
            for (int i = 0; i < confCount; i++) {
                if (confirmed[i].getSeat() == s) {
                    const Passenger& p = confirmed[i].getPassenger();
                    cout << "  " << left << setw(8) << s << setw(10) << confirmed[i].getPNR()
                         << setw(20) << p.getName() << setw(6) << p.getAge()
                         << setw(5) << p.getGender() << "CNF\n";
                    found = true;
                }
            }
            if (!found) cout << "  " << left << setw(8) << s << "-- vacant --\n";
        }
        for (int i = 0; i < waitCount; i++) {
            const Passenger& p = waiting[i].getPassenger();
            cout << "  " << left << setw(8) << "-" << setw(10) << waiting[i].getPNR()
                 << setw(20) << p.getName() << setw(6) << p.getAge()
                 << setw(5) << p.getGender() << "WL/" << (i + 1) << "\n";
        }
    }
};

/* ---------------- Train ---------------- */
class Train {
    int number;
    string name;
    TrainClass classes[3];
    static string normalise(string s) {
        for (size_t i = 0; i < s.size(); i++) s[i] = toupper(s[i]);
        return s;
    }
    TrainClass& findClass(const string& c) {
        string key = normalise(c);
        for (int i = 0; i < 3; i++) if (classes[i].getCode() == key) return classes[i];
        throw BookingException("Invalid class '" + c + "' (choose SL, 3A or 2A)");
    }
public:
    Train(int n, const string& nm) : number(n), name(nm) {
        classes[0] = TrainClass("SL", 4, 3);
        classes[1] = TrainClass("3A", 3, 3);
        classes[2] = TrainClass("2A", 2, 3);
    }

    // Book one or more passengers in a class. All-or-nothing: checks capacity first.
    vector<Ticket> bookTickets(const string& cls, const vector<Passenger>& list) {
        TrainClass& tc = findClass(cls);
        if (list.empty()) throw BookingException("No passengers supplied");
        if ((int)list.size() > tc.seatsLeft() + tc.wlLeft())
            throw BookingException("Over-booking: only " + to_string(tc.seatsLeft() + tc.wlLeft()) +
                                   " place(s) left in " + tc.getCode() + ", requested " +
                                   to_string(list.size()));
        vector<Ticket> out;
        for (size_t i = 0; i < list.size(); i++) {
            Ticket t = tc.book(list[i]);
            out.push_back(t);
            string st = t.isConfirmed() ? "CNF seat " + to_string(t.getSeat()) : "WAITING LIST";
            Logger::log("BOOK   PNR " + to_string(t.getPNR()) + " | " + tc.getCode() + " | " +
                        list[i].getName() + ", " + to_string(list[i].getAge()) + " | " + st);
        }
        return out;
    }

    void cancelTicket(const string& cls, int pnr) {
        TrainClass& tc = findClass(cls);
        Ticket cancelled, promoted;
        bool promo = tc.cancel(pnr, cancelled, promoted);
        Logger::log("CANCEL PNR " + to_string(pnr) + " | " + tc.getCode() + " | " +
                    cancelled.getPassenger().getName());
        cout << "Ticket " << pnr << " cancelled.\n";
        if (promo) {
            Logger::log("PROMOTE PNR " + to_string(promoted.getPNR()) + " | " + tc.getCode() + " | " +
                        promoted.getPassenger().getName() + " -> CNF seat " + to_string(promoted.getSeat()));
            cout << "Waiting passenger " << promoted.getPassenger().getName() << " (PNR "
                 << promoted.getPNR() << ") promoted to CONFIRMED, seat " << promoted.getSeat() << ".\n";
        }
    }

    void printChart() const {
        cout << "\n==================================================================\n"
             << "  RESERVATION CHART - Train " << number << " " << name << "\n"
             << "==================================================================";
        for (int i = 0; i < 3; i++) classes[i].printChart();
        cout << "\n";
        Logger::log("CHART  printed for train " + to_string(number));
    }
};

/* ---------------- Console helpers ---------------- */
void showTickets(const vector<Ticket>& v) {
    for (size_t i = 0; i < v.size(); i++)
        cout << "  PNR " << v[i].getPNR() << "  " << left << setw(15) << v[i].getPassenger().getName()
             << (v[i].isConfirmed() ? "CONFIRMED, seat " + to_string(v[i].getSeat()) : "WAITING LIST")
             << "\n";
}

int readInt(const string& prompt) {
    cout << prompt;
    string s; getline(cin, s);
    try { size_t pos; int v = stoi(s, &pos); if (pos != s.size()) throw 1; return v; }
    catch (...) { throw BookingException("'" + s + "' is not a valid number"); }
}

void tryBook(Train& t, const string& cls, const vector<Passenger>& p) {
    try { showTickets(t.bookTickets(cls, p)); }
    catch (const BookingException& e) { cout << "  [ERROR] " << e.what() << "\n"; Logger::log(string("ERROR  ") + e.what()); }
}

void runDemo(Train& t) {
    cout << "\n### DEMO ###\n\n1) Fill SL (4 seats) with 4 passengers:\n";
    vector<Passenger> a;
    a.push_back(Passenger("Prem", 20, 'M')); a.push_back(Passenger("Sonu", 21, 'M'));
    a.push_back(Passenger("Anita", 34, 'F')); a.push_back(Passenger("Ravi", 45, 'M'));
    tryBook(t, "SL", a);

    cout << "\n2) Two more SL passengers -> waiting list:\n";
    vector<Passenger> b;
    b.push_back(Passenger("Meena", 29, 'F')); b.push_back(Passenger("Karan", 52, 'M'));
    tryBook(t, "SL", b);

    cout << "\n3) 3A booking:\n";
    vector<Passenger> c; c.push_back(Passenger("Neha", 26, 'F')); c.push_back(Passenger("Arjun", 31, 'M'));
    tryBook(t, "3A", c);

    cout << "\n4) Error handling tests:\n";
    vector<Passenger> d; d.push_back(Passenger("Test", 30, 'M'));
    tryBook(t, "1A", d);                                   // invalid class
    try { Passenger bad("Baby", 150, 'M'); }               // invalid age
    catch (const BookingException& e) { cout << "  [ERROR] " << e.what() << "\n"; Logger::log(string("ERROR  ") + e.what()); }
    vector<Passenger> many;                                // over-booking
    for (int i = 0; i < 3; i++) many.push_back(Passenger("Extra" + to_string(i + 1), 40, 'M'));
    tryBook(t, "SL", many);

    t.printChart();

    cout << "5) Cancel confirmed ticket PNR 1000001 (SL) -> first waiting passenger promoted:\n";
    try { t.cancelTicket("SL", 1000001); }
    catch (const BookingException& e) { cout << "  [ERROR] " << e.what() << "\n"; }
    t.printChart();
    Logger::show();
}

int main(int argc, char* argv[]) {
    Train train(12956, "Jaipur Express");
    if (argc > 1 && string(argv[1]) == "demo") { runDemo(train); return 0; }

    int choice = -1;
    do {
        cout << "\n===== RAILWAY RESERVATION SYSTEM =====\n"
             << "1. Book ticket(s)\n2. Cancel ticket\n3. Print reservation chart\n"
             << "4. View transaction log\n5. Run demo\n0. Exit\n";
        try {
            choice = readInt("Choice: ");
            if (choice == 1) {
                cout << "Class (SL/3A/2A): "; string cls; getline(cin, cls);
                int n = readInt("Number of passengers: ");
                if (n < 1 || n > 6) throw BookingException("You can book 1 to 6 passengers at a time");
                vector<Passenger> list;
                for (int i = 0; i < n; i++) {
                    cout << "Passenger " << i + 1 << " name: "; string nm; getline(cin, nm);
                    int age = readInt("  Age: ");
                    cout << "  Gender (M/F/O): "; string g; getline(cin, g);
                    list.push_back(Passenger(nm, age, g.empty() ? ' ' : g[0]));
                }
                showTickets(train.bookTickets(cls, list));
            } else if (choice == 2) {
                cout << "Class (SL/3A/2A): "; string cls; getline(cin, cls);
                train.cancelTicket(cls, readInt("PNR: "));
            } else if (choice == 3) train.printChart();
            else if (choice == 4) Logger::show();
            else if (choice == 5) runDemo(train);
            else if (choice != 0) cout << "Invalid menu choice.\n";
        } catch (const BookingException& e) {
            cout << "[ERROR] " << e.what() << "\n";
            try { Logger::log(string("ERROR  ") + e.what()); } catch (...) {}
        }
    } while (choice != 0);
    cout << "Thank you!\n";
    return 0;
}
