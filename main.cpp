#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <unordered_map>
#include <random>
#include <windows.h> 

using namespace std;

int main() {
    
    SetConsoleOutputCP(CP_UTF8);

    int N;
    cout << "Enter Markov chain order (1-10): ";
    if (!(cin >> N) || N < 1 || N > 10) {
        cout << "Invalid order!" << endl;
        return 1;
    }

    unordered_map<string, unordered_map<string, int>> transitions;
    string model_filename = "model_" + to_string(N) + ".txt";
    ifstream check_model(model_filename);

    if (check_model.is_open()) {
        string line;
        while (getline(check_model, line)) {
            size_t tab1 = line.find('\t');
            size_t tab2 = line.find('\t', tab1 + 1);
            if (tab1 != string::npos && tab2 != string::npos) {
                string state = line.substr(0, tab1);
                string next = line.substr(tab1 + 1, tab2 - tab1 - 1);
                int count = stoi(line.substr(tab2 + 1));
                transitions[state][next] = count;
            }
        }
        check_model.close();
        cout << "Loaded cached model from " << model_filename << endl;
    } 
    else {
        cout << "Cache not found. Parsing data.txt..." << endl;
        
        
        ifstream file("data.txt");
        vector<string> words;
        string word;

        if (file.is_open()) {
            while (file >> word) {
               
                transform(word.begin(), word.end(), word.begin(), [](unsigned char c) {
                    return tolower(c);
                });

                word.erase(remove_if(word.begin(), word.end(), ::ispunct), word.end());

                if (!word.empty()) {
                    bool is_numeric = true;
                    for (char c : word) {
                        if (!isdigit(c)) {
                            is_numeric = false;
                            break;
                        }
                    }
                    if (is_numeric && word.length() > 4) {
                        continue;
                    }
                    words.push_back(word);
                }
            }
            file.close();
        } 
        else {
            cout << "Error while opening data.txt!" << endl;
            return 1;
        }

        if (words.size() > static_cast<size_t>(N)) {
            for (size_t i = 0; i < words.size() - N; ++i) {
                string state = "";
                for (int j = 0; j < N; ++j) {
                    state += words[i + j];
                    if (j < N - 1) state += " ";
                }
                string next_word = words[i + N];
                transitions[state][next_word]++;
            }
        }

        ofstream out_model(model_filename);
        if (out_model.is_open()) {
            for (const auto& outer : transitions) {
                for (const auto& inner : outer.second) {
                    out_model << outer.first << "\t" << inner.first << "\t" << inner.second << "\n";
                }
            }
            out_model.close();
            cout << "Saved built model to " << model_filename << endl;
        }
    }

    if (transitions.empty()) {
        cout << "Transition map is empty!" << endl;
        return 1;
    }

    vector<string> all_states;
    for (const auto& pair : transitions) {
        all_states.push_back(pair.first);
    }

    random_device rd;
    mt19937 gen(rd());

    string current_state = all_states[gen() % all_states.size()];
    cout << "\n--- Generated Order-" << N << " Text ---\n" << current_state << " ";

    for (int i = 0; i < 1000; ++i) {
        if (transitions.find(current_state) == transitions.end() || transitions[current_state].empty()) {
            current_state = all_states[gen() % all_states.size()];
            continue;
        }

        int total_weight = 0;
        for (const auto& pair : transitions[current_state]) {
            total_weight += pair.second;
        }

        uniform_int_distribution<> dis(0, total_weight - 1);
        int target = dis(gen);

        int current_weight = 0;
        string next_word = "";
        for (const auto& pair : transitions[current_state]) {
            current_weight += pair.second;
            if (target < current_weight) {
                next_word = pair.first;
                break;
            }
        }

        cout << next_word << " ";

        if (N == 1) {
            current_state = next_word;
        } else {
            size_t space_pos = current_state.find(' ');
            string continuous_state = current_state.substr(space_pos + 1);
            current_state = continuous_state + " " + next_word;
        }
    }
    cout << "\n--------------------------------\n" << endl;

    return 0;
}