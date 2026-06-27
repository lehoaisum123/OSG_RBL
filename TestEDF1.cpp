#include <iostream>
#include <iomanip>
#include <vector>
#include <algorithm>
#include <string>
#include <climits>

using namespace std;

// --- Structs ------------------------------------------------------------------
struct Process {
    int pid;
    int arrival;
    int burst;
    int deadline;
    int remaining;
    int start;
    int finish;
    int waiting;
    int turnaround;
    int response;
    bool started;
    bool deadlineMissed;
};

struct GanttBlock {
    int pid;
    int start;
    int end;
};

// --- Print helpers ------------------------------------------------------------
void printLine(char c = '-', int len = 70) {
    for (int i = 0; i < len; i++) cout << c;
    cout << endl;
}

void printTitle(const string& s) {
    printLine('=');
    int pad = (70 - (int)s.size()) / 2;
    for (int i = 0; i < pad; i++) cout << ' ';
    cout << s << endl;
    printLine('=');
}

void printSectionHeader(const string& s) {
    cout << endl;
    printLine('-');
    cout << "  " << s << endl;
    printLine('-');
}

// --- EDF Algorithm -----------------------------------------------------------
vector<GanttBlock> runEDF(vector<Process>& procs) {
    int n = procs.size();
    for (auto& p : procs) {
        p.remaining = p.burst;
        p.started   = false;
        p.start     = -1;
        p.finish    = 0;
        p.response  = -1;
    }

    vector<GanttBlock> gantt;
    int time = 0;
    int done = 0;
    int totalBurst = 0;
    for (auto& p : procs) totalBurst += p.burst;
    int maxTime = totalBurst + 10;

    while (done < n && time < maxTime) {
        // Find available process with earliest deadline
        int chosen = -1;
        int minDeadline = INT_MAX;
        for (int i = 0; i < n; i++) {
            if (procs[i].arrival <= time && procs[i].remaining > 0) {
                if (procs[i].deadline < minDeadline ||
                    (procs[i].deadline == minDeadline && procs[i].arrival < procs[chosen].arrival)) {
                    minDeadline = procs[i].deadline;
                    chosen = i;
                }
            }
        }

        if (chosen == -1) { time++; continue; }

        // Record response time
        if (procs[chosen].response == -1)
            procs[chosen].response = time - procs[chosen].arrival;

        // Merge or new block
        if (!gantt.empty() && gantt.back().pid == procs[chosen].pid)
            gantt.back().end = time + 1;
        else
            gantt.push_back({procs[chosen].pid, time, time + 1});

        procs[chosen].remaining--;
        time++;

        if (procs[chosen].remaining == 0) {
            procs[chosen].finish     = time;
            procs[chosen].turnaround = time - procs[chosen].arrival;
            procs[chosen].waiting    = procs[chosen].turnaround - procs[chosen].burst;
            procs[chosen].deadlineMissed = (time > procs[chosen].deadline);
            done++;
        }
    }
    return gantt;
}

// --- Console Gantt Chart ------------------------------------------------------
void printConsoleGantt(const vector<GanttBlock>& gantt) {
    printSectionHeader("GANTT CHART");

    // Top border
    cout << "  ";
    for (auto& g : gantt) {
        int w = g.end - g.start;
        cout << "+";
        for (int i = 0; i < w * 3; i++) cout << "-";
    }
    cout << "+" << endl;

    // PID row
    cout << "  ";
    for (auto& g : gantt) {
        int w = g.end - g.start;
        cout << "|";
        string label = "P" + to_string(g.pid);
        int spaces = w * 3 - (int)label.size();
        int lpad = spaces / 2, rpad = spaces - lpad;
        for (int i = 0; i < lpad; i++) cout << ' ';
        cout << label;
        for (int i = 0; i < rpad; i++) cout << ' ';
    }
    cout << "|" << endl;

    // Bottom border
    cout << "  ";
    for (auto& g : gantt) {
        int w = g.end - g.start;
        cout << "+";
        for (int i = 0; i < w * 3; i++) cout << "-";
    }
    cout << "+" << endl;

    // Time labels
    cout << "  ";
    int lastEnd = -1;
    for (auto& g : gantt) {
        int w = g.end - g.start;
        string t = to_string(g.start);
        cout << t;
        for (int i = (int)t.size(); i < w * 3; i++) cout << ' ';
        lastEnd = g.end;
    }
    cout << lastEnd << endl;
}

// --- Metrics Table ------------------------------------------------------------
void printMetrics(vector<Process>& procs) {
    printSectionHeader("PROCESS METRICS");

    cout << "  " << left
         << setw(6)  << "PID"
         << setw(10) << "Arrival"
         << setw(8)  << "Burst"
         << setw(10) << "Deadline"
         << setw(8)  << "Finish"
         << setw(10) << "Waiting"
         << setw(13) << "Turnaround"
         << setw(10) << "Response"
         << setw(10) << "Status"
         << endl;
    printLine('-');

    double sumWT = 0, sumTAT = 0, sumRT = 0;
    for (auto& p : procs) {
        sumWT  += p.waiting;
        sumTAT += p.turnaround;
        sumRT  += p.response;

        cout << "  " << left
             << setw(6)  << ("P" + to_string(p.pid))
             << setw(10) << p.arrival
             << setw(8)  << p.burst
             << setw(10) << p.deadline
             << setw(8)  << p.finish
             << setw(10) << p.waiting
             << setw(13) << p.turnaround
             << setw(10) << p.response
             << setw(10) << (p.deadlineMissed ? "MISSED" : "MET")
             << endl;
    }

    printLine('-');
    int n = procs.size();
    cout << "  " << left
         << setw(6)  << "AVG"
         << setw(10) << "-"
         << setw(8)  << "-"
         << setw(10) << "-"
         << setw(8)  << "-"
         << setw(10) << fixed << setprecision(2) << sumWT/n
         << setw(13) << fixed << setprecision(2) << sumTAT/n
         << setw(10) << fixed << setprecision(2) << sumRT/n
         << endl;
}

// --- Summary ------------------------------------------------------------------
void printSummary(vector<Process>& procs, const vector<GanttBlock>& gantt) {
    printSectionHeader("PERFORMANCE SUMMARY");

    int n = procs.size();
    double sumWT = 0, sumTAT = 0, sumRT = 0;
    int missed = 0;
    for (auto& p : procs) {
        sumWT  += p.waiting;
        sumTAT += p.turnaround;
        sumRT  += p.response;
        if (p.deadlineMissed) missed++;
    }

    int totalTime = gantt.empty() ? 0 : gantt.back().end;
    int busyTime  = 0;
    for (auto& g : gantt) busyTime += g.end - g.start;
    double cpuUtil = totalTime > 0 ? (double)busyTime / totalTime * 100.0 : 0;

    auto metric = [&](const string& label, const string& val) {
        cout << "  " << left << setw(28) << label << val << endl;
    };

    metric("Average Waiting Time   :", to_string((int)(sumWT/n*100)/100.0).substr(0,5) + " ms");
    metric("Average Turnaround Time:", to_string((int)(sumTAT/n*100)/100.0).substr(0,5) + " ms");
    metric("Average Response Time  :", to_string((int)(sumRT/n*100)/100.0).substr(0,5) + " ms");

    string util = to_string((int)cpuUtil) + "." +
                  to_string((int)(cpuUtil*10)%10) + "%";
    metric("CPU Utilization        :", util);
    metric("Total Execution Time   :", to_string(totalTime) + " ms");
    metric("Deadlines Missed       :", to_string(missed) + " / " + to_string(n));
}

// --- Input --------------------------------------------------------------------
vector<Process> inputProcesses() {
    printTitle("  EDF CPU SCHEDULING SIMULATOR  ");
    cout << endl;
    cout << "  Earliest Deadline First (Preemptive)" << endl;
    cout << "  Lower deadline = higher priority" << endl << endl;

    int n;
    cout << "  Enter number of processes: ";
    cin >> n;

    vector<Process> procs(n);
    cout << endl;
    for (int i = 0; i < n; i++) {
        procs[i].pid = i + 1;
        cout << "  --- Process P" << i+1 << " ---" << endl;
        cout << "    Arrival Time  : "; cin >> procs[i].arrival;
        cout << "    Burst Time    : "; cin >> procs[i].burst;
        cout << "    Deadline      : "; cin >> procs[i].deadline;
        cout << endl;
    }
    return procs;
}

// --- Main ---------------------------------------------------------------------
int main() {
    vector<Process> procs = inputProcesses();

    vector<GanttBlock> gantt = runEDF(procs);

    printConsoleGantt(gantt);
    printMetrics(procs);
    printSummary(procs, gantt);

    printLine('=');
    cout << endl;

    return 0;
}