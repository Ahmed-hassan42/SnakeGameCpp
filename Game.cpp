#include <windows.h>
#include <iostream>
#include <cstdlib> 
#include <list>
using namespace std;

struct Consol {
	HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
	HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
	CONSOLE_SCREEN_BUFFER_INFO csbi;
	int width;
	int height;

	void updateSize() { // this function surves nothing but readability. we could do this in the constructor.
		GetConsoleScreenBufferInfo(hConsole, &csbi);
		width = csbi.srWindow.Right - csbi.srWindow.Left + 1;
		height = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
	}
	Consol() {
		this->updateSize();
		CONSOLE_CURSOR_INFO cursorInfo;
		cursorInfo.bVisible = false;// set visibility
		cursorInfo.dwSize = 1;
		SetConsoleCursorInfo(hConsole, &cursorInfo);

	}
};

class Snake {
	list<COORD> body;   // store coordinates of the snake
	WORD lastDirection; // keep last movement direction

public:
	Snake() {
		// initialize with one segment
		COORD start = { 0,0 };
		body.push_back(start);
		lastDirection = VK_RIGHT; // default direction
	}

	list<COORD> getBody() {
		return body;
	}

	COORD getHead() {
		return body.front();
	}

	void setSnakeInTheMiddle(Consol& consol) {
		COORD mid;
		mid.X = consol.width / 2;
		mid.Y = consol.height / 2;
		body.clear();
		body.push_back(mid);

		SetConsoleCursorPosition(consol.hConsole, mid);
		std::cout << 'x';
	}

	void moveSnake(WORD vk, Consol& consol, bool grow = false) {
		if (vk != VK_UP && vk != VK_DOWN && vk != VK_LEFT && vk != VK_RIGHT) {
			vk = lastDirection; // keep moving in same direction if no new input
		}
		lastDirection = vk;

		// current head
		COORD head = body.front();

		// erase tail (only if not growing)
		if (!grow) {
			COORD tail = body.back();
			SetConsoleCursorPosition(consol.hConsole, tail);
			std::cout << ' ';
			body.pop_back();
		}

		// move head
		switch (vk) {
		case VK_UP:    head.Y -= 1; break;
		case VK_DOWN:  head.Y += 1; break;
		case VK_LEFT:  head.X -= 1; break;
		case VK_RIGHT: head.X += 1; break;
		}

		// insert new head at front
		body.push_front(head);

		// draw head
		SetConsoleCursorPosition(consol.hConsole, head);
		std::cout << 'x';
	}

	void grow() {
		// just a marker: movement function will keep tail instead of erasing it
	}

	bool isEdgeReachedYet(Consol& consol) {
		COORD head = getHead();
		if (head.X < 1 || head.X >= consol.width) return true;
		if (head.Y < 1 || head.Y >= consol.height) return true;
		return false;
	}
};



class Apple {
	char internalApple;
	COORD appleCoordinates;
	void printAtLocationThenRestoreCursor(Consol consol) {
		COORD originalPos = consol.csbi.dwCursorPosition;
		SetConsoleCursorPosition(consol.hConsole, appleCoordinates);
		cout << internalApple;
		SetConsoleCursorPosition(consol.hConsole, originalPos);
	}
public:

	char getApple() {
		return internalApple;
	}


	COORD getCoord() {
		return appleCoordinates;
	}
	Apple() {
		internalApple = '0';
	}
	void randomMoveApple(Consol consol) {
		srand(time(NULL));
		appleCoordinates.X = rand() % consol.width;
		appleCoordinates.Y = rand() % consol.height;
		printAtLocationThenRestoreCursor(consol);

	}


};

int main() {
	Consol consol;
	Snake snake;
	Apple apple;

	// put snake in the middle and place apple randomly
	snake.setSnakeInTheMiddle(consol);
	apple.randomMoveApple(consol);

	INPUT_RECORD record;
	DWORD events;
	WORD direction = VK_RIGHT; // default movement

	while (true) {
		// check if there’s input without blocking
		if (PeekConsoleInput(consol.hIn, &record, 1, &events) && events > 0) {
			ReadConsoleInput(consol.hIn, &record, 1, &events);

			if (record.EventType == KEY_EVENT && record.Event.KeyEvent.bKeyDown) {
				WORD newDir = record.Event.KeyEvent.wVirtualKeyCode;

				// only accept valid arrow keys
				if (newDir == VK_UP || newDir == VK_DOWN || newDir == VK_LEFT || newDir == VK_RIGHT) {
					direction = newDir;
				}
			}
		}

		// get current positions
		COORD tempApple = apple.getCoord();
		COORD tempSnake = snake.getHead();

		// check collision with apple
		if (tempApple.X == tempSnake.X && tempApple.Y == tempSnake.Y) {
			apple.randomMoveApple(consol);
			snake.moveSnake(direction, consol, true); // grow = true
		}
		else {
			snake.moveSnake(direction, consol, false); // normal move
		}

		// check collision with walls
		if (snake.isEdgeReachedYet(consol)) {
			COORD gameOverPos;
			gameOverPos.X = 0;
			gameOverPos.Y = consol.height - 1;
			SetConsoleCursorPosition(consol.hConsole, gameOverPos);
			std::cout << "Game Over" << std::endl;
			break;
		}
		Sleep(100); // control snake speed
	}
	std::cin.get();
	return 0;
}
