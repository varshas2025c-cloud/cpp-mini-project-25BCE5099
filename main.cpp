#include <iostream>
#include <vector>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <emscripten.h>

using namespace std;

// ─────────────────────────────────────────────
//  Employee
// ─────────────────────────────────────────────
class Employee {
private:
    int    empID;
    string name;
    double basicPay;
    double otHours;

public:
    Employee() : empID(0), name(""), basicPay(0), otHours(0) {}
    Employee(int id, const string &n, double basic, double ot)
        : empID(id), name(n), basicPay(basic), otHours(ot) {}

    int    getEmpID()    const { return empID; }
    string getName()     const { return name; }
    double getBasicPay() const { return basicPay; }
    double getOTHours()  const { return otHours; }
    void   setOTHours(double ot) { otHours = ot; }
    double getOTRate()   const { return 200.0; }

    double calculateGross() const { return basicPay + otHours * getOTRate(); }

    double calculateTax() const {
        double g = calculateGross();
        if      (g <= 20000) return g * 0.05;
        else if (g <= 40000) return g * 0.10;
        else if (g <= 60000) return g * 0.15;
        else                 return g * 0.20;
    }

    double calculateNetPay() const { return calculateGross() - calculateTax(); }

    string toFileString() const {
        stringstream ss;
        ss << empID << "," << name << "," << basicPay << "," << otHours;
        return ss.str();
    }

    // This format is parsed by JS's getAllEmployees():
    //   ID: 1001 | Name: Varsha | Basic: 25000.00 | OT: 8.00 hrs | Net Pay: 27360.00
    string toListString() const {
        stringstream ss;
        ss << fixed << setprecision(2);
        ss << "ID: "     << empID
           << " | Name: " << name
           << " | Basic: " << basicPay
           << " | OT: "    << otHours << " hrs"
           << " | Net Pay: " << calculateNetPay();
        return ss.str();
    }
};

// ─────────────────────────────────────────────
//  PayrollSystem
// ─────────────────────────────────────────────
class PayrollSystem {
private:
    vector<Employee> employees;
    string fileName;

public:
    PayrollSystem(const string &file = "employees.txt") : fileName(file) { loadFromFile(); }

    bool isUniqueID(int id) const {
        for (const auto &e : employees)
            if (e.getEmpID() == id) return false;
        return true;
    }

    int findByID(int id) const {
        for (int i = 0; i < (int)employees.size(); i++)
            if (employees[i].getEmpID() == id) return i;
        return -1;
    }

    string addEmployee(int id, const string &name, double basic, double ot) {
        if (!isUniqueID(id))  return "ERROR: Duplicate Employee ID not allowed.\n";
        if (basic < 0)         return "ERROR: Basic Pay must be non-negative.\n";
        if (ot < 0)            return "ERROR: OT Hours must be non-negative.\n";
        employees.push_back(Employee(id, name, basic, ot));
        saveToFile();
        return "Employee added successfully.\n";
    }

    string updateOvertime(int id, double ot) {
        int i = findByID(id);
        if (i == -1) return "ERROR: Employee not found.\n";
        if (ot < 0)  return "ERROR: OT Hours must be non-negative.\n";
        employees[i].setOTHours(ot);
        saveToFile();
        stringstream ss;
        ss << fixed << setprecision(2);
        ss << "Overtime updated successfully.\n";
        ss << "ID: " << employees[i].getEmpID()
           << " | Name: " << employees[i].getName()
           << " | New OT: " << employees[i].getOTHours() << " hrs"
           << " | Net Pay: " << employees[i].calculateNetPay() << "\n";
        return ss.str();
    }

    string generatePayslip(int id) const {
        int i = findByID(id);
        if (i == -1) return "ERROR: Employee not found.\n";
        stringstream ss;
        ss << fixed << setprecision(2);
        ss << "PAYSLIP\n";
        ss << "ID: "    << employees[i].getEmpID()       << "\n";
        ss << "Name: "  << employees[i].getName()         << "\n";
        ss << "Basic: " << employees[i].getBasicPay()     << "\n";
        ss << "OT: "    << employees[i].getOTHours()      << " hrs\n";
        ss << "Gross: " << employees[i].calculateGross()  << "\n";
        ss << "Tax: "   << employees[i].calculateTax()    << "\n";
        ss << "Net: "   << employees[i].calculateNetPay() << "\n";
        return ss.str();
    }

    string totalSalaryPayout() const {
        double total = 0;
        for (const auto &e : employees) total += e.calculateNetPay();
        stringstream ss;
        ss << fixed << setprecision(2);
        ss << "Total salary payout: " << total << "\n";
        return ss.str();
    }

    string highestPaidEmployee() const {
        if (employees.empty()) return "No employee records available.\n";
        int mx = 0;
        for (int i = 1; i < (int)employees.size(); i++)
            if (employees[i].calculateNetPay() > employees[mx].calculateNetPay()) mx = i;
        stringstream ss;
        ss << fixed << setprecision(2);
        ss << "Highest Paid: " << employees[mx].getName()
           << " (ID: " << employees[mx].getEmpID() << ")"
           << " | Net Pay: " << employees[mx].calculateNetPay() << "\n";
        return ss.str();
    }

    // IMPORTANT: format must match JS regex in getAllEmployees()
    string displayAllEmployees() const {
        if (employees.empty()) return "No employee records found.\n";
        stringstream ss;
        ss << fixed << setprecision(2);
        for (const auto &e : employees)
            ss << e.toListString() << "\n";
        return ss.str();
    }

    void saveToFile() const {
        ofstream f(fileName);
        if (!f) return;
        for (const auto &e : employees) f << e.toFileString() << "\n";
    }

    void loadFromFile() {
        employees.clear();
        ifstream f(fileName);
        if (!f) return;
        string line;
        while (getline(f, line)) {
            if (line.empty()) continue;
            stringstream ss(line);
            string si, sn, sb, so;
            getline(ss, si, ','); getline(ss, sn, ',');
            getline(ss, sb, ','); getline(ss, so, ',');
            try {
                employees.push_back(Employee(stoi(si), sn, stod(sb), stod(so)));
            } catch (...) {}
        }
    }
};

// ─────────────────────────────────────────────
//  Global state
// ─────────────────────────────────────────────
PayrollSystem payroll("employees.txt");
string outputBuffer;

// Step machine:
//   0        = waiting for menu choice
//   1,2,3,4  = Add Employee fields
//   10,11    = Update Overtime fields
//   20       = Payslip field
int    step      = 0;
int    tempID    = 0;
string tempName  = "";
double tempBasic = 0.0;
double tempOT    = 0.0;

bool parseInt_(const string &s, int &v) {
    if (s.empty()) return false;
    try { size_t p; v = stoi(s, &p); return p == s.size(); } catch(...){ return false; }
}
bool parseDouble_(const string &s, double &v) {
    if (s.empty()) return false;
    try { size_t p; v = stod(s, &p); return p == s.size(); } catch(...){ return false; }
}

// ─────────────────────────────────────────────
//  Exported C API
// ─────────────────────────────────────────────
extern "C" {

EMSCRIPTEN_KEEPALIVE
void initSystem() {
    outputBuffer.clear();
    step = 0; tempID = 0; tempName = ""; tempBasic = 0.0; tempOT = 0.0;
}

/*
 * processInput(token)
 *
 * JavaScript calls this once per token in sequence, matching the step machine.
 * For "Add Employee":
 *   call('1')  → sets step=1
 *   call(id)   → stores id, step=2
 *   call(name) → stores name, step=3
 *   call(basic)→ stores basic, step=4
 *   call(ot)   → executes, step=0, writes result to outputBuffer
 *
 * For reports (4,5,6), a single call('4') is enough — step stays 0.
 */
EMSCRIPTEN_KEEPALIVE
void processInput(const char *input) {
    string in = input ? string(input) : "";

    // ─── MENU SELECTION ─────────────────────
    if (step == 0) {
        int choice;
        if (!parseInt_(in, choice)) {
            outputBuffer += "ERROR: Invalid menu choice.\n"; return;
        }
        switch (choice) {
            case 1: step = 1;  break;
            case 2: step = 10; break;
            case 3: step = 20; break;
            case 4:
                outputBuffer += payroll.totalSalaryPayout(); break;
            case 5:
                outputBuffer += payroll.highestPaidEmployee(); break;
            case 6:
                outputBuffer += payroll.displayAllEmployees(); break;
            default:
                outputBuffer += "ERROR: Invalid choice.\n";
        }
        return;
    }

    // ─── ADD EMPLOYEE ────────────────────────
    if (step == 1) {
        if (!parseInt_(in, tempID)) { outputBuffer += "ERROR: Invalid ID.\n"; step=0; return; }
        step = 2; return;
    }
    if (step == 2) { tempName = in; step = 3; return; }
    if (step == 3) {
        if (!parseDouble_(in, tempBasic) || tempBasic < 0) {
            outputBuffer += "ERROR: Basic Pay must be non-negative.\n"; step=0; return;
        }
        step = 4; return;
    }
    if (step == 4) {
        if (!parseDouble_(in, tempOT) || tempOT < 0) {
            outputBuffer += "ERROR: OT Hours must be non-negative.\n"; step=0; return;
        }
        outputBuffer += payroll.addEmployee(tempID, tempName, tempBasic, tempOT);
        step = 0; return;
    }

    // ─── UPDATE OVERTIME ────────────────────
    if (step == 10) {
        if (!parseInt_(in, tempID)) { outputBuffer += "ERROR: Invalid ID.\n"; step=0; return; }
        step = 11; return;
    }
    if (step == 11) {
        if (!parseDouble_(in, tempOT) || tempOT < 0) {
            outputBuffer += "ERROR: OT Hours must be non-negative.\n"; step=0; return;
        }
        outputBuffer += payroll.updateOvertime(tempID, tempOT);
        step = 0; return;
    }

    // ─── GENERATE PAYSLIP ───────────────────
    if (step == 20) {
        if (!parseInt_(in, tempID)) { outputBuffer += "ERROR: Invalid ID.\n"; step=0; return; }
        outputBuffer += payroll.generatePayslip(tempID);
        step = 0; return;
    }
}

EMSCRIPTEN_KEEPALIVE
const char* getOutput() { return outputBuffer.c_str(); }

EMSCRIPTEN_KEEPALIVE
void resetOutput() { outputBuffer.clear(); }

} // extern "C"

int main() { initSystem(); return 0; }
