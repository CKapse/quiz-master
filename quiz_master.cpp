#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <ctime>
using namespace std;

class Question {
protected:
    string questionText;
    string options[4];
    int correctOption;
    int marks;
public:
    Question(string q, string o1, string o2, string o3, string o4, int correct, int m)
        : questionText(q), correctOption(correct), marks(m) {
        options[0]=o1; options[1]=o2; options[2]=o3; options[3]=o4;
    }
    virtual void display() {
        cout << "\n" << questionText << "\n";
        for (int i=0; i<4; i++) cout << (i+1) << ". " << options[i] << "\n";
    }
    virtual bool checkAnswer(int ans) { return ans == correctOption; }
    virtual int getMarks() { return marks; }
    virtual string getType() { return "MCQ"; }
    string getQuestionText() { return questionText; }
    int getCorrect() { return correctOption; }
    string getOption(int i) { return options[i]; }
    virtual ~Question() {}
};

class BonusQuestion : public Question {
    int penalty;
public:
    BonusQuestion(string q, string o1, string o2, string o3, string o4, int correct, int m, int pen)
        : Question(q,o1,o2,o3,o4,correct,m), penalty(pen) {}
    void display() override {
        cout << "\n[BONUS] ";
        Question::display();
        cout << "(Correct=+" << marks << ", Wrong=-" << penalty << ")\n";
    }
    string getType() override { return "Bonus"; }
    int getPenalty() { return penalty; }
};

class TimedQuestion : public Question {
    int timeLimit;
public:
    TimedQuestion(string q, string o1, string o2, string o3, string o4, int correct, int m, int t)
        : Question(q,o1,o2,o3,o4,correct,m), timeLimit(t) {}
    void display() override {
        cout << "\n[TIMED - " << timeLimit << "s] ";
        Question::display();
    }
    string getType() override { return "Timed"; }
};

class Category {
    string name;
    vector<Question*> questions;
public:
    Category(string n) : name(n) {}
    void addQuestion(Question* q) { questions.push_back(q); }
    string getName() { return name; }
    vector<Question*>& getQuestions() { return questions; }
    int size() { return questions.size(); }
    ~Category() { for (auto q : questions) delete q; }
};

class FileHandler {
public:
    static bool loadCategory(const string& filename, Category& cat) {
        ifstream file(filename);
        if (!file.is_open()) return false;
        string line;
        while (getline(file, line)) {
            if (line.empty() || line[0]=='#') continue;
            stringstream ss(line);
            string type,q,o1,o2,o3,o4;
            int correct, marks;
            getline(ss,type,'|'); getline(ss,q,'|');
            getline(ss,o1,'|'); getline(ss,o2,'|');
            getline(ss,o3,'|'); getline(ss,o4,'|');
            ss >> correct; ss.ignore(); ss >> marks;
            if (type=="MCQ")
                cat.addQuestion(new Question(q,o1,o2,o3,o4,correct,marks));
            else if (type=="BONUS") {
                int pen; ss.ignore(); ss >> pen;
                cat.addQuestion(new BonusQuestion(q,o1,o2,o3,o4,correct,marks,pen));
            } else if (type=="TIMED") {
                int t; ss.ignore(); ss >> t;
                cat.addQuestion(new TimedQuestion(q,o1,o2,o3,o4,correct,marks,t));
            }
        }
        file.close();
        return true;
    }
    static void saveScore(const string& name, const string& cat, int score, int total) {
        ofstream file("scores.txt", ios::app);
        time_t now = time(0);
        string dt = ctime(&now); dt.pop_back();
        file << name << "|" << cat << "|" << score << "/" << total << "|" << dt << "\n";
        file.close();
    }
    static void showLeaderboard() {
        ifstream file("scores.txt");
        if (!file.is_open()) { cout << "No scores yet.\n"; return; }
        cout << "\n===== LEADERBOARD =====\n";
        printf("%-15s %-15s %-10s %s\n","Player","Category","Score","Date");
        cout << string(60,'-') << "\n";
        string line;
        while (getline(file, line)) {
            stringstream ss(line);
            string name,cat,score,date;
            getline(ss,name,'|'); getline(ss,cat,'|');
            getline(ss,score,'|'); getline(ss,date);
            printf("%-15s %-15s %-10s %s\n",name.c_str(),cat.c_str(),score.c_str(),date.c_str());
        }
        file.close();
    }
};

class Quiz {
    string playerName;
    Category* category;
    int score, totalMarks;
    vector<bool> results;
public:
    Quiz(string name, Category* cat) : playerName(name), category(cat), score(0), totalMarks(0) {}
    void start() {
        cout << "\n==========================\n";
        cout << " QUIZ: " << category->getName() << "\n";
        cout << " Player: " << playerName << "\n";
        cout << "==========================\n";
        cout << "Questions: " << category->size() << "\n";
        for (int i=0; i<category->size(); i++) {
            Question* q = category->getQuestions()[i];
            cout << "\nQ" << (i+1) << ". [" << q->getType() << "]";
            q->display();
            int ans;
            cout << "Answer (1-4): ";
            cin >> ans;
            while (ans<1||ans>4) { cout << "Invalid, try again: "; cin >> ans; }
            bool correct = q->checkAnswer(ans);
            results.push_back(correct);
            if (correct) {
                score += q->getMarks();
                cout << "Correct! +" << q->getMarks() << " marks\n";
            } else {
                BonusQuestion* bq = dynamic_cast<BonusQuestion*>(q);
                if (bq) { score -= bq->getPenalty(); cout << "Wrong! -" << bq->getPenalty() << " marks. "; }
                else cout << "Wrong! ";
                cout << "Answer: " << q->getOption(q->getCorrect()-1) << "\n";
            }
            totalMarks += q->getMarks();
        }
        showResult();
    }
    void showResult() {
        int correct = 0;
        for (bool r : results) if (r) correct++;
        double pct = totalMarks>0 ? score*100.0/totalMarks : 0;
        cout << "\n========= RESULT =========\n";
        cout << "Player  : " << playerName << "\n";
        cout << "Category: " << category->getName() << "\n";
        cout << "Correct : " << correct << "/" << category->size() << "\n";
        cout << "Score   : " << score << "/" << totalMarks << "\n";
        cout << "Percent : " << pct << "%\n";
        string grade = pct>=80?"A - Excellent!":pct>=60?"B - Good":pct>=40?"C - Average":"D - Needs Improvement";
        cout << "Grade   : " << grade << "\n";
        cout << "==========================\n";
        FileHandler::saveScore(playerName, category->getName(), score, totalMarks);
    }
};

void createSampleFile(const string& filename) {
    ofstream f(filename);
    f << "# Format: TYPE|Question|Opt1|Opt2|Opt3|Opt4|CorrectNum|Marks[|extra]\n";
    f << "MCQ|What does OOP stand for?|Object Oriented Programming|Open Office Protocol|Object Output Program|Oriented Parsing|1|10\n";
    f << "MCQ|Which is a pillar of OOP?|Compilation|Encapsulation|Iteration|Declaration|2|10\n";
    f << "BONUS|Which keyword is used for inheritance in C++?|extends|inherits|:|public|3|15|5\n";
    f << "TIMED|What is polymorphism?|Many classes|Many objects|One interface many forms|Many functions|3|10|30\n";
    f << "MCQ|Which access specifier hides data?|public|protected|private|friend|3|10\n";
    f.close();
    cout << "Sample file created: " << filename << "\n";
}

int main() {
    cout << "╔══════════════════════════╗\n";
    cout << "║      QUIZ MASTER v1.0    ║\n";
    cout << "╚══════════════════════════╝\n";
    string playerName;
    cout << "Enter your name: ";
    getline(cin, playerName);
    int choice;
    do {
        cout << "\n--- MAIN MENU ---\n";
        cout << "1. Start Quiz\n2. View Leaderboard\n3. Generate Sample Question File\n4. Exit\nChoice: ";
        cin >> choice; cin.ignore();
        if (choice==1) {
            string filename, catName;
            cout << "Category name: "; getline(cin, catName);
            cout << "Question file path: "; getline(cin, filename);
            Category* cat = new Category(catName);
            if (!FileHandler::loadCategory(filename, *cat) || cat->size()==0) {
                cout << "Failed to load questions.\n";
                delete cat;
            } else {
                cout << "Loaded " << cat->size() << " questions.\n";
                Quiz quiz(playerName, cat);
                quiz.start();
                delete cat;
            }
        } else if (choice==2) {
            FileHandler::showLeaderboard();
        } else if (choice==3) {
            string fname; cout << "Filename (e.g. cpp.txt): "; getline(cin, fname);
            createSampleFile(fname);
        }
    } while (choice!=4);
    cout << "Goodbye, " << playerName << "!\n";
    return 0;
}
