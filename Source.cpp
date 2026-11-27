#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <ctime>
#include <cstdlib>
#include <chrono>
#include <algorithm>
#include <stdexcept>
#include <memory>
#include <cctype>
#include <windows.h>
using namespace std;
class ICipher {
public:
	virtual string encrypt(const string& text) const = 0;
	virtual string decrypt(const string& text) const = 0;
	virtual~ICipher() = default;
};
class XorCipher : public ICipher {
private:
	char key;
public:
	explicit XorCipher(char encryptionKey) : key(encryptionKey) {}
	string encrypt(const string& text) const override {
		string result = text;
		transform(text.begin(), text.end(), result.begin(), [this](char c) {
			return c ^ key;
			});
		return result;
	
	}
	string decrypt(const string& text)const override {
		return encrypt(text);
	}
};
class WordRepository {
private:
	string filename;
	const ICipher& cipher;
	vector<string> words;
	void createDefaultEncryptedFile() const {
		vector<string> defaultWords = {
			"ENCAPSULATION", "POLYMORPHISM", "INHERITANCE", "ABSTRACTION",
			"CONSTRUCTOR", "DESTRUCTOR", "ALGORITHM", "CONTAINER",
			"ITERATOR", "EXCEPTION", "NAMESPACE", "TEMPLATE"
		};
		ofstream outFile(filename, ios::binary);
		if (!outFile.is_open()) {
			throw runtime_error("Не вдалося створити файл зі словами: " + filename);
		}
		for (const auto& word : defaultWords) {
			outFile << cipher.encrypt(word) << "\n";
		}
	}
public:
	WordRepository(string file, const ICipher& cipherStrategy)
		: filename(move(file)), cipher(cipherStrategy) {
	}

	void loadWords() {
		ifstream checkFile(filename);
		if (!checkFile.good()) {
			createDefaultEncryptedFile();
		}
		checkFile.close();
		ifstream inFile(filename, ios::binary);
		if (!inFile.is_open()) {
			throw runtime_error("Помилка відкриття зашифрованого файлу: " + filename);
		}
		words.clear();
		string line;
		while (getline(inFile, line)) {
			if (!line.empty()) {
				if (line.back() == '\r') line.pop_back();
				words.push_back(cipher.decrypt(line));
			}
		}
		if (words.empty()) {
			throw runtime_error("Файл порожній або пошкоджений!");

		}
	}
	string getRandomWord() const {
		if (words.empty()) {
			throw logic_error("Словник не завантажений!");
		}
		return words[rand() % words.size()];
	}
};
class GameStats {
private:
	string secretWord;
	vector<char> usedLetters;
	int totalAttempts = 0;
	int errors = 0;
	long long durationSeconds = 0;

public:
	explicit GameStats(string word) : secretWord(move(word)) {}

	void addAttempt(char letter, bool isError) {
		usedLetters.push_back(letter);
		totalAttempts++;
		if (isError) {
			errors++;
		}
	}
	void setDuration(long long seconds) {
		durationSeconds = seconds;
	}
	bool isLetterUsed(char letter)const {
		return find(usedLetters.begin(), usedLetters.end(), letter) != usedLetters.end();
	}
	int getErrors()const { return errors; }
	const vector<char>& getUsedLetters() const { return usedLetters; }

	
	friend ostream& operator<<(ostream& os, const GameStats& stats) {
		os << "\n========================================\n";
		os << "СТАТИСТИКА ГРИ:\n";
		os << " - Шукане слово:     " << stats.secretWord << "\n";
		os << " - Витрачений час:   " << stats.durationSeconds << " сек.\n";
		os << " - Кількість спроб:  " << stats.totalAttempts << " (помилок: " << stats.errors << ")\n";
		os << " - Літери гравця:    ";
		for (size_t i = 0; i < stats.usedLetters.size(); ++i) {
			os << stats.usedLetters[i] << (i + 1 < stats.usedLetters.size() ? ", " : "");
		}
		os << "\n========================================\n";
		return os;
	}
};
class HangmanGame {
private:
	static constexpr int MAX_ERRORS = 6; // Статична константа класу
	string secretWord;
	string maskedWord;
	GameStats stats;

	void drawGallows() const {
		int err = stats.getErrors();
		cout << "\n  +---+\n";
		cout << "  |   |\n";
		cout << "  |   " << (err >= 1 ? "O" : " ") << "\n";
		cout << "  |  " << (err >= 3 ? "/" : " ") << (err >= 2 ? "|" : " ") << (err >= 4 ? "\\" : " ") << "\n";
		cout << "  |  " << (err >= 5 ? "/" : " ") << " " << (err >= 6 ? "\\" : " ") << "\n";
		cout << "  |\n";
		cout << "=========\n";
	}

	void displayBoard() const {
		drawGallows();
		cout << "\nСлово: ";
		for (char c : maskedWord) cout << c << " ";

		cout << "\nВикористані літери: ";
		for (char c : stats.getUsedLetters()) cout << c << " ";

		cout << "\nЗалишилось помилок: " << (MAX_ERRORS - stats.getErrors()) << "\n";
	}

	char readValidGuess() const {
		while (true) {
			cout << "Введіть літеру: ";
			char guess;
			cin >> guess;
			guess = static_cast<char>(toupper(static_cast<unsigned char>(guess)));

			if (!isalpha(static_cast<unsigned char>(guess))) {
				cout << "Помилка вводу! Введіть латинську літеру.\n";
				continue;
			}
			if (stats.isLetterUsed(guess)) {
				cout << "Ви вже вводили літеру '" << guess << "'. Спробуйте іншу.\n";
				continue;
			}
			return guess;
		}
	}

	void processGuess(char guess) {
		bool found = false;
		for (size_t i = 0; i < secretWord.length(); ++i) {
			if (secretWord[i] == guess) {
				maskedWord[i] = guess;
				found = true;
			}
		}

		stats.addAttempt(guess, !found);

		if (found) {
			cout << "Чудово! Літера '" << guess << "' є у слові.\n";
		}
		else {
			cout << "На жаль, літери '" << guess << "' немає.\n";
		}
	}

public:
	explicit HangmanGame(string word)
		: secretWord(move(word)),
		maskedWord(secretWord.length(), '_'),
		stats(secretWord) {
	}

	void run() {
		cout << "=== ГРА «ШИБЕНИЦЯ» (ООП + STL) ===\n";
		auto startTime = chrono::steady_clock::now();

		while (stats.getErrors() < MAX_ERRORS && maskedWord != secretWord) {
			displayBoard();
			char guess = readValidGuess();
			processGuess(guess);
		}

		auto endTime = chrono::steady_clock::now();
		auto elapsed = chrono::duration_cast<chrono::seconds>(endTime - startTime).count();
		stats.setDuration(elapsed);

		
		drawGallows();
		if (maskedWord == secretWord) {
			cout << "\nВІТАЄМО! ВИ ПЕРЕМОГЛИ!\n";
		}
		else {
			cout << "\nГРА ЗАКІНЧЕНА! ВИ ПРОГРАЛИ.\n";
		}

		
		cout << stats;
	}
};


int main() {
	SetConsoleCP(65001);
	SetConsoleOutputCP(65001);
	srand(static_cast<unsigned int>(time(nullptr)));

	try {
		
		unique_ptr<ICipher> cipher = make_unique<XorCipher>('K');

		
		WordRepository repository("words.enc", *cipher);
		repository.loadWords();

		
		HangmanGame game(repository.getRandomWord());
		game.run();

	}
	catch (const exception& ex) {
		cerr << "\nКритична помилка програми: " << ex.what() << endl;
		return 1;
	}

	return 0;
}