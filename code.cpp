#include <bits/stdc++.h>
using namespace std;

const int MAX_TEAMS = 10005;
const int MAX_PROBLEMS = 26;

enum Status {
    ACCEPTED,
    WRONG_ANSWER,
    RUNTIME_ERROR,
    TIME_LIMIT_EXCEED,
    ALL_STATUS
};

Status parseStatus(const string& s) {
    if (s == "Accepted") return ACCEPTED;
    if (s == "Wrong_Answer") return WRONG_ANSWER;
    if (s == "Runtime_Error") return RUNTIME_ERROR;
    if (s == "Time_Limit_Exceed") return TIME_LIMIT_EXCEED;
    return ALL_STATUS;
}

string statusToString(Status st) {
    switch (st) {
        case ACCEPTED: return "Accepted";
        case WRONG_ANSWER: return "Wrong_Answer";
        case RUNTIME_ERROR: return "Runtime_Error";
        case TIME_LIMIT_EXCEED: return "Time_Limit_Exceed";
        default: return "";
    }
}

struct Submission {
    char problem;
    Status status;
    int time;
};

struct ProblemInfo {
    int incorrect_before;
    int solved_time;
    int incorrect_after_freeze;
    int submissions_after_freeze;
    bool solved;
    bool frozen;

    ProblemInfo() : incorrect_before(0), solved_time(-1), incorrect_after_freeze(0),
                    submissions_after_freeze(0), solved(false), frozen(false) {}
};

struct Team {
    string name;
    map<char, ProblemInfo> problems;
    vector<Submission> submissions;
    int solved_count;
    int total_penalty;
    vector<int> solve_times;

    Team() : solved_count(0), total_penalty(0) {}
    Team(const string& n) : name(n), solved_count(0), total_penalty(0) {}
};

int num_teams = 0;
map<string, int> team_index;
Team teams[MAX_TEAMS];

bool competition_started = false;
int duration_time = 0;
int problem_count = 0;
int freeze_time = -1;
bool is_frozen = false;
bool has_flushed = false;

vector<pair<int, int>> current_ranking; // (team_index, rank)

void calculateRanking() {
    current_ranking.clear();
    for (int i = 0; i < num_teams; i++) {
        current_ranking.push_back({i, 0});
    }

    if (!has_flushed) {
        sort(current_ranking.begin(), current_ranking.end(), [](const auto& a, const auto& b) {
            return teams[a.first].name < teams[b.first].name;
        });
        return;
    }

    sort(current_ranking.begin(), current_ranking.end(), [](const auto& a, const auto& b) {
        int ai = a.first, bi = b.first;
        const Team& ta = teams[ai];
        const Team& tb = teams[bi];

        if (ta.solved_count != tb.solved_count) {
            return ta.solved_count > tb.solved_count;
        }
        if (ta.total_penalty != tb.total_penalty) {
            return ta.total_penalty < tb.total_penalty;
        }

        const auto& sta = ta.solve_times;
        const auto& stb = tb.solve_times;
        int min_len = min(sta.size(), stb.size());
        for (int i = min_len - 1; i >= 0; i--) {
            if (sta[i] != stb[i]) {
                return sta[i] < stb[i];
            }
        }
        if (sta.size() != stb.size()) {
            return sta.size() < stb.size();
        }
        return ta.name < tb.name;
    });
}

int getTeamRanking(int team_idx) {
    for (size_t i = 0; i < current_ranking.size(); i++) {
        if (current_ranking[i].first == team_idx) {
            return i + 1;
        }
    }
    return -1;
}

void flushScoreboard() {
    has_flushed = true;
    for (int i = 0; i < num_teams; i++) {
        Team& t = teams[i];
        t.solved_count = 0;
        t.total_penalty = 0;
        t.solve_times.clear();

        for (auto& p : t.problems) {
            ProblemInfo& info = p.second;
            if (info.solved && !info.frozen) {
                t.solved_count++;
                int penalty = 20 * info.incorrect_before + info.solved_time;
                t.total_penalty += penalty;
                t.solve_times.push_back(info.solved_time);
            }
        }
        sort(t.solve_times.begin(), t.solve_times.end());
    }
    calculateRanking();
}

void freezeScoreboard() {
    if (is_frozen) {
        cout << "[Error]Freeze failed: scoreboard has been frozen.\n";
        return;
    }
    is_frozen = true;
    freeze_time = -1;
    for (int i = 0; i < num_teams; i++) {
        for (auto& p : teams[i].problems) {
            ProblemInfo& info = p.second;
            if (!info.solved) {
                info.frozen = true;
                info.incorrect_after_freeze = 0;
                info.submissions_after_freeze = 0;
            }
        }
    }
    cout << "[Info]Freeze scoreboard.\n";
}

string getProblemDisplay(const ProblemInfo& info) {
    if (info.frozen) {
        char buf[50];
        if (info.incorrect_before == 0) {
            sprintf(buf, "0/%d", info.submissions_after_freeze);
        } else {
            sprintf(buf, "-%d/%d", info.incorrect_before, info.submissions_after_freeze);
        }
        return string(buf);
    } else if (info.solved) {
        if (info.incorrect_before == 0) {
            return "+";
        } else {
            char buf[50];
            sprintf(buf, "+%d", info.incorrect_before);
            return string(buf);
        }
    } else {
        if (info.incorrect_before == 0) {
            return ".";
        } else {
            char buf[50];
            sprintf(buf, "-%d", info.incorrect_before);
            return string(buf);
        }
    }
}

void printScoreboard() {
    for (size_t i = 0; i < current_ranking.size(); i++) {
        int idx = current_ranking[i].first;
        const Team& t = teams[idx];
        cout << t.name << " " << (i + 1) << " " << t.solved_count << " " << t.total_penalty;
        for (char c = 'A'; c < 'A' + problem_count; c++) {
            auto it = t.problems.find(c);
            if (it != t.problems.end()) {
                cout << " " << getProblemDisplay(it->second);
            } else {
                cout << " .";
            }
        }
        cout << "\n";
    }
}

void scrollScoreboard() {
    if (!is_frozen) {
        cout << "[Error]Scroll failed: scoreboard has not been frozen.\n";
        return;
    }

    flushScoreboard();
    cout << "[Info]Scroll scoreboard.\n";
    printScoreboard();

    while (true) {
        int lowest_rank = -1;
        int lowest_team_idx = -1;
        char smallest_problem = 'Z' + 1;

        for (size_t i = 0; i < current_ranking.size(); i++) {
            int idx = current_ranking[i].first;
            Team& t = teams[idx];
            for (char c = 'A'; c < 'A' + problem_count; c++) {
                auto it = t.problems.find(c);
                if (it != t.problems.end() && it->second.frozen) {
                    if ((int)i > lowest_rank || ((int)i == lowest_rank && c < smallest_problem)) {
                        lowest_rank = i;
                        lowest_team_idx = idx;
                        smallest_problem = c;
                    }
                }
            }
        }

        if (lowest_team_idx == -1) break;

        Team& t = teams[lowest_team_idx];
        ProblemInfo& info = t.problems[smallest_problem];

        vector<pair<int, int>> old_ranking = current_ranking;
        int old_rank = -1;
        for (size_t i = 0; i < old_ranking.size(); i++) {
            if (old_ranking[i].first == lowest_team_idx) {
                old_rank = i;
                break;
            }
        }

        info.frozen = false;

        if (info.solved) {
            t.solved_count++;
            int penalty = 20 * info.incorrect_before + info.solved_time;
            t.total_penalty += penalty;
            t.solve_times.push_back(info.solved_time);
            sort(t.solve_times.begin(), t.solve_times.end());
        }

        calculateRanking();
        int new_rank = -1;
        for (size_t i = 0; i < current_ranking.size(); i++) {
            if (current_ranking[i].first == lowest_team_idx) {
                new_rank = i;
                break;
            }
        }

        if (new_rank < old_rank) {
            int replaced_idx = old_ranking[new_rank].first;
            cout << t.name << " " << teams[replaced_idx].name << " "
                 << t.solved_count << " " << t.total_penalty << "\n";
        }
    }

    is_frozen = false;
    printScoreboard();
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    string line;
    while (getline(cin, line)) {
        if (line.empty()) continue;

        istringstream iss(line);
        string cmd;
        iss >> cmd;

        if (cmd == "ADDTEAM") {
            string team_name;
            iss >> team_name;

            if (competition_started) {
                cout << "[Error]Add failed: competition has started.\n";
            } else if (team_index.find(team_name) != team_index.end()) {
                cout << "[Error]Add failed: duplicated team name.\n";
            } else {
                team_index[team_name] = num_teams;
                teams[num_teams] = Team(team_name);
                num_teams++;
                cout << "[Info]Add successfully.\n";
            }
        } else if (cmd == "START") {
            string duration_str, problem_str;
            iss >> duration_str >> duration_time >> problem_str >> problem_count;

            if (competition_started) {
                cout << "[Error]Start failed: competition has started.\n";
            } else {
                competition_started = true;
                calculateRanking();
                cout << "[Info]Competition starts.\n";
            }
        } else if (cmd == "SUBMIT") {
            char problem_name;
            string by_str, team_name, with_str, status_str, at_str;
            int time;

            iss >> problem_name >> by_str >> team_name >> with_str >> status_str >> at_str >> time;

            int idx = team_index[team_name];
            Team& t = teams[idx];
            Status status = parseStatus(status_str);

            t.submissions.push_back({problem_name, status, time});

            ProblemInfo& info = t.problems[problem_name];

            if (is_frozen) {
                info.submissions_after_freeze++;
                if (status != ACCEPTED) {
                    info.incorrect_after_freeze++;
                }
            } else {
                if (status != ACCEPTED && !info.solved) {
                    info.incorrect_before++;
                } else if (status == ACCEPTED && !info.solved) {
                    info.solved = true;
                    info.solved_time = time;
                }
            }
        } else if (cmd == "FLUSH") {
            flushScoreboard();
            cout << "[Info]Flush scoreboard.\n";
        } else if (cmd == "FREEZE") {
            freezeScoreboard();
        } else if (cmd == "SCROLL") {
            scrollScoreboard();
        } else if (cmd == "QUERY_RANKING") {
            string team_name;
            iss >> team_name;

            if (team_index.find(team_name) == team_index.end()) {
                cout << "[Error]Query ranking failed: cannot find the team.\n";
            } else {
                int idx = team_index[team_name];
                int rank = getTeamRanking(idx);
                cout << "[Info]Complete query ranking.\n";
                if (is_frozen) {
                    cout << "[Warning]Scoreboard is frozen. The ranking may be inaccurate until it were scrolled.\n";
                }
                cout << "[" << team_name << "] NOW AT RANKING " << rank << "\n";
            }
        } else if (cmd == "QUERY_SUBMISSION") {
            string team_name, where_str, problem_str, and_str, status_str;
            iss >> team_name >> where_str >> problem_str >> and_str >> status_str;

            if (team_index.find(team_name) == team_index.end()) {
                cout << "[Error]Query submission failed: cannot find the team.\n";
            } else {
                int idx = team_index[team_name];
                Team& t = teams[idx];

                string problem_part = problem_str.substr(8);
                string status_part = status_str.substr(7);

                char problem_filter = 0;
                if (problem_part != "ALL") {
                    problem_filter = problem_part[0];
                }

                Status status_filter = ALL_STATUS;
                if (status_part != "ALL") {
                    status_filter = parseStatus(status_part);
                }

                Submission* result = nullptr;
                for (auto& sub : t.submissions) {
                    bool match_problem = (problem_filter == 0 || sub.problem == problem_filter);
                    bool match_status = (status_filter == ALL_STATUS || sub.status == status_filter);
                    if (match_problem && match_status) {
                        result = &sub;
                    }
                }

                cout << "[Info]Complete query submission.\n";
                if (result == nullptr) {
                    cout << "Cannot find any submission.\n";
                } else {
                    cout << "[" << team_name << "] " << result->problem << " "
                         << statusToString(result->status) << " " << result->time << "\n";
                }
            }
        } else if (cmd == "END") {
            cout << "[Info]Competition ends.\n";
            break;
        }
    }

    return 0;
}
