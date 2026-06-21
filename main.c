#define _CRT_SECURE_NO_WARNINGS
#define _CRT_NONSTDC_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <Windows.h>
#include <math.h>
#include <time.h>
#include <mmsystem.h>
#include <process.h>
#pragma comment(lib,"winmm.lib")


// 색상 정의
#define BLACK	0
#define BLUE1	1
#define GREEN1	2
#define CYAN1	3
#define RED1	4
#define MAGENTA1 5
#define YELLOW1	6
#define GRAY1	7
#define GRAY2	8
#define BLUE2	9
#define GREEN2	10
#define CYAN2	11
#define RED2	12
#define MAGENTA2 13
#define YELLOW2	14
#define WHITE	15


#define ESC	0x1b // ESC key 값


#define STAR '*'
#define BLANK '.'


#define SPECIAL1 0xe0 // 특수키는 0xe0 + key 값으로 구성된다.
#define SPECIAL2 0x00 // keypad 경우 0x00 + key 로 구성된다.

#define UP  0x48 // Up key는 0xe0 + 0x48 두개의 값이 들어온다.
#define DOWN 0x50
#define LEFT 0x4b
#define RIGHT 0x4d

#define UP2		'w'
#define DOWN2	's'
#define LEFT2	'a'
#define RIGHT2	'd'

#define WIDTH 80
#define HEIGHT 24


int hidden_index; // Hidden 화면 번호 0 or 1
HANDLE scr_handle[2]; // 화면 버퍼 변수
long long frame_count = 0;



void PlayBgm(char* filename) {
	int filenameLength = strlen(filename) + 1; // Length including null terminator
	// Calculate the required buffer size for the wide-character string



	int bufferSize = MultiByteToWideChar(CP_UTF8, 0, filename, filenameLength, NULL, 0);
	// Allocate memory for the wide-character string
	TCHAR* wideFilename = (TCHAR*)malloc(bufferSize * sizeof(TCHAR));
	// Convert the char* filename to a TCHAR wide-character string
	MultiByteToWideChar(CP_UTF8, 0, filename, filenameLength, wideFilename, bufferSize);
	PlaySound(NULL, NULL, 0); // 기존에 play중인 bgm stop

	PlaySound(wideFilename, NULL, SND_FILENAME | SND_LOOP | SND_ASYNC);
}


HANDLE pipeHandle2;// P1과 통신하기 위한 named pipe
void SendMsg(char* message) {
	// Send a message to p1 to change the BGM
	//gotoxy(0, 0); printf("Sending %s", message);
	DWORD bytesWritten;
	WriteFile(pipeHandle2, message, strlen(message), &bytesWritten, NULL);

	if (strcmp(message, "quit") == 0)
		CloseHandle(pipeHandle2);
}


void scr_init()
{
	int i;
	CONSOLE_CURSOR_INFO cci;

	cci.dwSize = 1;
	cci.bVisible = FALSE;
	// 화면 버퍼 2개를 만든다.
	for (i = 0; i < 2; i++) {
		scr_handle[i] = CreateConsoleScreenBuffer(GENERIC_READ | GENERIC_WRITE, 0, NULL, CONSOLE_TEXTMODE_BUFFER, NULL);
		// 커서를 숨긴다.
		SetConsoleCursorInfo(scr_handle[i], &cci);
	}
	// 0번 화면이 default
	SetConsoleActiveScreenBuffer(scr_handle[0]);
	hidden_index = 1; // 1번 화면이 Hidden Screen
}

void ChangeScreenSize(HANDLE hnd, COORD NewSize)
{
	//HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
	SMALL_RECT DisplayArea = { 0, 0, 0, 0 };
	CONSOLE_SCREEN_BUFFER_INFO SBInfo;
	GetConsoleScreenBufferInfo(hnd, &SBInfo);
	DisplayArea.Bottom = NewSize.Y;
	DisplayArea.Right = NewSize.X;
	SetConsoleWindowInfo(hnd, 1, &DisplayArea);
}

void ChangeBuffSize(HANDLE hnd, COORD NewSize)
{
	SetConsoleScreenBufferSize(hnd, NewSize);
}

void scr_switch()
{
	// hidden 을 active 로 변경한다.
	SetConsoleActiveScreenBuffer(scr_handle[hidden_index]);
	// active를 hidden으로 변경한다.
	hidden_index = !hidden_index; // 0 <-> 1 toggle
}

void scr_clear()
{
	COORD Coor = { 0, 0 };
	DWORD dw;
	// hidden screen를 clear한다.
	// WIDTH*2 * HEIGHT 값은 [속성]에서 설정한 값과 정확히 같아야 한다.
	// 즉, 화면 속성에서 너비(W)=80, 높이(H)=25라면 특수 문자는 2칸씩 이므로 WIDTH=40, HEIGHT=25이다.
	FillConsoleOutputCharacter(scr_handle[hidden_index], ' ', WIDTH * 2 * HEIGHT, Coor, &dw);
}

void scr_release()
{
	CloseHandle(scr_handle[0]);
	CloseHandle(scr_handle[1]);
}

void gotoxy(int x, int y) //내가 원하는 위치로 커서 이동
{
	COORD pos; // Windows.h 에 정의
	pos.X = x;
	pos.Y = y;
	SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), pos);
}

void textcolor(int fg_color, int bg_color)
{
	SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), fg_color | bg_color << 4);
}

void removeCursor(void) { // 커서를 안보이게 한다
	CONSOLE_CURSOR_INFO curInfo;
	GetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &curInfo);
	curInfo.bVisible = 0;
	SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &curInfo);
}

void showCursor(void) { // 커서를 보이게 한다
	CONSOLE_CURSOR_INFO curInfo;
	GetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &curInfo);
	curInfo.bVisible = 1;
	SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &curInfo);
}

void cls() // 화면 지우기
{
	char cmd[100];
	system("cls");
}

// box 그리기 함수, ch 문자로 (x1,y1) ~ (x2,y2) box를 그린다.
void draw_box(int x1, int y1, int x2, int y2, char ch)
{
	int x, y;
	for (x = x1; x <= x2; x++) {
		gotoxy(x, y1);
		printf("%c", ch);
		gotoxy(x, y2);
		printf("%c", ch);
	}
	y1--;
	y2--;
	//가로줄을 그릴 때 이미 찍힌 점 제외
	for (y = y1; y <= y2; y++) {
		gotoxy(x1, y);
		printf("%c", ch);
		gotoxy(x2, y);
		printf("%c", ch);
	}
	//완성할것
}

void putstar(int x, int y, char ch)
{
	gotoxy(x, y);
	putchar(ch);
}

void erasestar(int x, int y)
{
	gotoxy(x, y);
	putchar(BLANK);
}





//--------------------------------------------------------------------------


#define MAP_COL 50
#define MAP_ROW 20
#define MIN_MAP_COL 5
#define MIN_MAP_ROW 4

typedef struct {
	int x, y;
	int middle_x;
	int middle_y;
	int w, h;
}ROOM;


int room_size = 0;
ROOM room[20];
int player_x;
int player_y;
int exit_x;
int exit_y;

typedef struct {
	int type;
	int monster_x;
	int monster_y;
	int monster_hp;
	int monster_str;
	int die;
}monster;
int monster_count;

typedef struct {
	int level;
	int maxhp;
	int hp;
	int str;
	int exp;
	int arm;
	int maxexp;
	int hungry;
}player_status;

player_status stat;

typedef struct {
	int item_value;
	int item_x;
	int item_y;
	int use;
}Item;

int item_count;

Item* item;

int flooor;

int fighting = 0;

void room_create(int *room_col, int *room_row, int *room_x,int *room_y) {
	*room_col = MIN_MAP_COL + rand() % 6;
	*room_row = MIN_MAP_ROW + rand() % 4;

	*room_x = rand() % (MAP_COL - *room_col);
	*room_y = rand() % (MAP_ROW - *room_row);
	return;
}

int distance(ROOM r1, ROOM r2) {
	int x;
	int y;
	int dis;
	x = r2.middle_x - r1.middle_x;
	y = r2.middle_y - r1.middle_y;
	dis = x*x + y*y;
	return dis;
}

void link_room(int map[MAP_COL][MAP_ROW], ROOM r1, ROOM r2) {
	int x;
	int y;
	int startx;
	int endx;
	int starty;
	int endy;
	int i;
	int minus_x;
	int minus_y;

	if (r1.middle_x < r2.middle_x) {
		startx = r1.middle_x + (r1.w-3) / 2;
		endx = r2.middle_x - (r2.w-3) / 2;
	}
	else {
		startx = r1.middle_x - (r1.w-3) / 2;
		endx = r2.middle_x + (r2.w-3) / 2;
	}

	if (r1.middle_y < r2.middle_y) {
		starty = r1.middle_y + (r1.h-3) / 2;
		endy = r2.middle_y - (r2.h-3) / 2;
	}
	else {
		starty = r1.middle_y - (r1.h-3) / 2;
		endy = r2.middle_y + (r2.h-3) / 2;
	}

	x = endx - startx;
	y = endy - starty;

	if (x < 0) {
		minus_x = -1;
		x = -x;
	}
	else minus_x = 1;
	if (y < 0) {
		minus_y = -1;
		y = -y;
	}
	else minus_y = 1;

	// x의 절댓값이 더 크면 가로로 절반 이동 후 세로로 이동해서 연결
	// y의 절댓값이 더 크거나 같으면 세로로 절반 이동 후 가로로 이동해서 연결
	if (x * x > y * y) {
		// 가로로 절반 이동
		for (i = 0; i <= x / 2; i++) {
			// 허공을 만나면 길로 바꿈
			if (map[startx][starty] == 0) {
				map[startx][starty] = 15;
			}
			// 우측 세로벽을 만나면 문으로 바꿈
			else if (map[startx][starty] == 3) {
				map[startx][starty] = 11;
			}
			// 좌측 세로벽을 만나면 문으로 바꿈
			else if (map[startx][starty] == 4) {
				map[startx][starty] = 10;
			}
			// 가로벽을 만나면 문으로 바꿈
			else if (map[startx][starty] == 2) {
				map[startx][starty] = 12;
			}

			// 모서리를 만나면 우회함
			else if (map[startx][starty] == 5 || map[startx][starty] == 6) {
				map[startx - minus_x][starty + minus_y] = 15;

				starty += minus_y;
				i--;
				continue;
			}
			startx += minus_x;
		}
		startx -= minus_x;

		// 세로로 이동
		int TF = 0;
		for (i = 0; i <= y; i++) {
			if (map[startx][starty] == 0) {
				map[startx][starty] = 15;
			}
			// 우측 세로벽을 만나면 문으로 바꿈
			else if (map[startx][starty] == 3 && TF == 0) {
				map[startx][starty] = 11;
				TF = 1;
			}
			// 좌측 세로벽을 만나면 문으로 바꿈
			else if (map[startx][starty] == 4 && TF == 0) {
				map[startx][starty] = 10;
				TF = 1;
			}
			// 가로벽을 만나면 문으로 바꿈
			else if (map[startx][starty] == 2) {
				map[startx][starty] = 12;
			}
			// 모서리를 만나면 우회함
			else if (map[startx][starty] == 5 || map[startx][starty] == 6) {
				map[startx + minus_x][starty - minus_y] = 15;
				
				startx += minus_x;
				i--;
				continue;
			}
			starty += minus_y;
		}
		starty -= minus_y;
		
		// 가로로 나머지 이동
		for (i = x / 2; i <= x; i++) {
			// 허공을 만나면 길로 바꿈
			if (map[startx][starty] == 0) {
				map[startx][starty] = 15;
			}
			// 우측 세로벽을 만나면 문으로 바꿈
			else if (map[startx][starty] == 3) {
				map[startx][starty] = 11;
			}
			// 좌측 세로벽을 만나면 문으로 바꿈
			else if (map[startx][starty] == 4) {
				map[startx][starty] = 10;
			}

			// 가로벽을 만나면 문으로 바꿈
			else if (map[startx][starty] == 2) {
				map[startx][starty] = 12;
			}
			// 모서리를 만나면 우회함
			else if (map[startx][starty] == 5 || map[startx][starty] == 6) {
				map[startx - minus_x][starty + minus_y] = 15;

				starty += minus_y;
				i--;
				continue;
			}
			startx += minus_x;
		}
		startx -= minus_x;
	}
	else {
		// 세로로 절반 이동
		for (i = 0; i <= y / 2; i++) {
			// 허공을 만나면 길로 바꿈
			if (map[startx][starty] == 0) {
				map[startx][starty] = 15;
			}
			// 가로벽을 만나면 문으로 바꿈
			else if (map[startx][starty] == 2) {
				map[startx][starty] = 12;
			}
			// 우측 세로벽을 만나면 문으로 바꿈
			else if (map[startx][starty] == 3) {
				map[startx][starty] = 11;
			}
			// 좌측 세로벽을 만나면 문으로 바꿈
			else if (map[startx][starty] == 4) {
				map[startx][starty] = 10;
			}
			// 모서리를 만나면 우회함
			else if (map[startx][starty] == 5 || map[startx][starty] == 6) {
				map[startx + minus_x][starty - minus_y] = 15;

				startx += minus_x;
				i--;
				continue;
			}
			starty += minus_y;
		}
		starty -= minus_y;
		int TF = 0;
		// 가로로 이동
		for (i = 0; i <= x; i++) {
			if (map[startx][starty] == 0) {
				map[startx][starty] = 15;
			}
			// 우측 세로벽을 만나면 문으로 바꿈
			else if (map[startx][starty] == 3) {
				map[startx][starty] = 11;
			}
			// 좌측 세로벽을 만나면 문으로 바꿈
			else if (map[startx][starty] == 4) {
				map[startx][starty] = 10;
			}
			// 가로벽을 만나면 문으로 바꿈
			else if (map[startx][starty] == 2 && TF == 0) {
				map[startx][starty] = 12;
				TF = 1;
			}
			// 모서리를 만나면 우회함
			else if (map[startx][starty] == 5 || map[startx][starty] == 6) {
				map[startx - minus_x][starty + minus_y] = 15;

				starty += minus_y;
				i--;
				continue;
			}
			startx += minus_x;
		}
		startx -= minus_x;

		// 세로로 나머지 이동
		for (i = y / 2; i <= y; i++) {
			// 허공을 만나면 길로 바꿈
			if (map[startx][starty] == 0) {
				map[startx][starty] = 15;
			}
			// 가로벽을 만나면 문으로 바꿈
			else if (map[startx][starty] == 2) {
				map[startx][starty] = 12;
			}
			// 우측 세로벽을 만나면 문으로 바꿈
			else if (map[startx][starty] == 3) {
				map[startx][starty] = 11;
			}
			// 좌측 세로벽을 만나면 문으로 바꿈
			else if (map[startx][starty] == 4) {
				map[startx][starty] = 10;
			}
			// 모서리를 만나면 우회함
			else if (map[startx][starty] == 5 || map[startx][starty] == 6) {
				map[startx + minus_x][starty - minus_y] = 15;

				startx += minus_x;
				i--;
				continue;
			}
			starty += minus_y;
		}
		starty -= minus_y;

	}

}


void print_status(int map[MAP_COL][MAP_ROW]) {
	textcolor(BLACK, WHITE);

	printf(" %d층 level:%d   hp:%d/%d   str:%3d   arm:%2d   exp:%d/%d   hungry:%3d                 \n", flooor, stat.level, stat.hp, stat.maxhp, stat.str, stat.arm, stat.exp, stat.maxexp, stat.hungry);
	printf(" 플레이어:★  탈출구:◎  회복약 : ♥  경험치병 : ◈  식량 : Θ  \n");
	printf(" 몬스터:S~, G-, O!   보스:&   노래 시작/종료 : esc           ");


}


void print_map(int map[MAP_COL][MAP_ROW], monster* mon) {
	int i;
	int j;
	int k;
	int view = 0;
	int view_level;
	int x;
	int y;
	int l;

	if (map[player_x][player_y] == 1 || map[player_x][player_y] == 10|| map[player_x][player_y] == 11 || map[player_x][player_y] == 12) {
		view_level = 4;
	}
	else if (map[player_x][player_y] == 15) {
		view_level = 2;
	}
	else {
		view_level = 1;
	}

	// 0은 허공, 1은 방, 2는 가로벽, 3은 우측 세로벽, 4는 좌측 세로벽, 
	// 5는 좌측 모서리, 6은 우측 모서리
	// 10은 좌측 문, 11은 우측문, 12는 상하문
	// 15는 길


	// 미로, 플레이어, 아이템, 몬스터 순으로 출력

	for (i = 0; i < MAP_COL; i++) {
		for (j = 0; j < MAP_ROW; j++) {
			gotoxy(i*2,j);
			x = player_x - i;
			y = player_y - j;

			if (x < 0) {
				x = -x;
			}
			if (y < 0) {
				y = -y;
			}
			// 사각형 시야
			//if (i >= player_x - view_level && i <= player_x + view_level && j >= player_y - view_level && j <= player_y + view_level){
			//	view = 1;
			//}

			//원형 시야
			if (x* x + y * y <= view_level * view_level) {
				view = 1;
			}
			else {
				view = 0;
			}
			// 플레이어의 좌표 5*5안이면 아이템 등등 출력 그 외엔 회색 네모로 표현?
			if (i==player_x && j == player_y) {
				if (fighting == 0) {
					textcolor(GRAY1, WHITE);

				}
				else {
					textcolor(YELLOW2, RED1);
				}

				printf("＠ ");

				if (fighting == 0) {
					textcolor(BLACK, WHITE);

				}
				else {
					textcolor(BLACK, RED1);

				}
			}
			
			else if (map[i][j] == 0) {
				printf("  ");
			}
			else if (map[i][j] == 1) {
				if (view == 1)
					printf("□ ");
				else {
					printf("■ ");
				}
			}
			else if (map[i][j] == 2) {
				printf("--");
			}
			else if (map[i][j] == 3) {
				printf(" |");
			}
			else if (map[i][j] == 4) {
				printf("| ");
			}
			else if (map[i][j] == 5) {
				printf(" +");
			}
			else if (map[i][j] == 6) {
				printf("+ ");
			}
			else if (map[i][j] == 10) {
				if (view == 1) {
					// 글씨 색 노랑/갈색으로 변경

					if (fighting == 0) {
						textcolor(YELLOW1, WHITE);

					}
					else {
						textcolor(YELLOW1, RED1);
					}

					printf("D ");

					if (fighting == 0) {
						textcolor(BLACK, WHITE);

					}
					else {
						textcolor(BLACK, RED1);

					}
				}
				else {
					printf("| ");
				}
			}
			else if (map[i][j] == 11) {
				if (view == 1) {
					// 글씨 색 노랑/갈색으로 변경

					if (fighting == 0) {
						textcolor(YELLOW1, WHITE);

					}
					else {
						textcolor(YELLOW1, RED1);
					}

					printf(" D");

					if (fighting == 0) {
						textcolor(BLACK, WHITE);

					}
					else {
						textcolor(BLACK, RED1);

					}
				}
				else {
					printf(" |");
				}
			}
			else if (map[i][j] == 12) {
				if (view == 1) {
					// 글씨 색 노랑/갈색으로 변경

					if (fighting == 0) {
						textcolor(YELLOW1, WHITE);

					}
					else {
						textcolor(YELLOW1, RED1);
					}


					printf("D-");

					if (fighting == 0) {
						textcolor(BLACK, WHITE);

					}
					else {
						textcolor(BLACK, RED1);

					}
				}
				else {
					printf("--");
				}
			}
			else if (map[i][j] == 15) {
				if (view == 1) {
					printf("□ ");
				}
				else {
					printf("■ ");
				}
			}

			for (l = 0; l < item_count; l++) {
				if (i == item[l].item_x && j == item[l].item_y) {
					gotoxy(i * 2, j);
					if (view == 0){
						printf("■ ");
					}
					else {
						if (item[l].use == 1) {

						}
						else if (item[l].item_value == 0) {
							// 회복약

							if (fighting == 0) {
								textcolor(RED2, WHITE);

							}
							else {
								textcolor(RED2, RED1);
							}


							printf("♥ ");

							if (fighting == 0) {
								textcolor(BLACK, WHITE);

							}
							else {
								textcolor(BLACK, RED1);

							}
						}
						else if (item[l].item_value == 1) {
							// 식량

							if (fighting == 0) {
								textcolor(YELLOW2, WHITE);

							}
							else {
								textcolor(YELLOW2, RED1);
							}


							printf("Θ ");

							if (fighting == 0) {
								textcolor(BLACK, WHITE);

							}
							else {
								textcolor(BLACK, RED1);

							}
						}
						else if (item[l].item_value == 2) {
							// 경험치

							if (fighting == 0) {
								textcolor(BLUE1, WHITE);

							}
							else {
								textcolor(BLUE1, RED1);
							}


							printf("◈ ");

							if (fighting == 0) {
								textcolor(BLACK, WHITE);

							}
							else {
								textcolor(BLACK, RED1);

							}
						}
					}
				}
			}

			if (i == exit_x && j == exit_y) {
				gotoxy(i * 2, j);
				if (view == 1) {
					if (fighting == 0) {
						textcolor(BLUE1, WHITE);

					}
					else {
						textcolor(BLUE1, RED1);
					}

					printf("◎ ");
					if (fighting == 0) {
						textcolor(BLACK, WHITE);

					}
					else {
						textcolor(BLACK, RED1);

					}
				}
				else {
					printf("■ ");
				}
			}

			for (k = 0; k < monster_count; k++) {
				if (i == mon[k].monster_x && j == mon[k].monster_y) {
					gotoxy(i * 2, j);
					if (view == 1) {
						if (mon[k].type == 0) {
							// snake

							if (fighting == 0) {
								textcolor(MAGENTA2, WHITE);

							}
							else {
								textcolor(MAGENTA2, RED1);
							}


							printf("S~");

							if (fighting == 0) {
								textcolor(BLACK, WHITE);

							}
							else {
								textcolor(BLACK, RED1);

							}
						}
						else if (mon[k].type == 1) {
							// oak

							if (fighting == 0) {
								textcolor(MAGENTA2, WHITE);

							}
							else {
								textcolor(MAGENTA2, RED1);
							}


							printf("O!");

							if (fighting == 0) {
								textcolor(BLACK, WHITE);

							}
							else {
								textcolor(BLACK, RED1);

							}
						}
						else if(mon[k].type == 2) {
							// goblin

							if (fighting == 0) {
								textcolor(MAGENTA2, WHITE);

							}
							else {
								textcolor(MAGENTA2, RED1);
							}


							printf("G-");

							if (fighting == 0) {
								textcolor(BLACK, WHITE);

							}
							else {
								textcolor(BLACK, RED1);

							}
						}
						else {
							// boss

							if (fighting == 0) {
								textcolor(MAGENTA1, WHITE);

							}
							else {
								textcolor(MAGENTA1, RED1);
							}


							printf("＆ ");

							if (fighting == 0) {
								textcolor(BLACK, WHITE);

							}
							else {
								textcolor(BLACK, RED1);

							}
						}
					}
					else {
						printf("■ ");
					}
				}
			}
		}


	}
	printf("\n");
	print_status(map);
}

void mon_create(int map[MAP_COL][MAP_ROW], monster* mon, int index, double power) {
	int i;

	for (i = index; i < monster_count; i++) {
		do{
			mon[i].monster_x = rand() % MAP_COL;
			mon[i].monster_y = rand() % MAP_ROW;
		} while (map[mon[i].monster_x][mon[i].monster_y] != 1 ||(mon[i].monster_x == player_x && mon[i].monster_y == player_y));
		mon[i].monster_hp = (7 + rand() % 20)*power;
		mon[i].monster_str = (5 + rand() % 6)*power;
		mon[i].die = 0;

		if (flooor >= 3 && index == monster_count-1) {
			mon[i].type = 3;
		}
		else {
			mon[i].type = rand() % 3;
		}
	}
}

void gameover() {
	//게임 오버 화면 출력
	cls();
	draw_box(0, 0, MAP_COL * 2, MAP_ROW + 2, '*');
	
	gotoxy(20, 7);
	printf(" ■■■■    ■■■   ■   ■  ■■■■■         ■■■   ■   ■  ■■■■■  ■■■■■");

	gotoxy(20, 8);
	printf("■       ■   ■  ■■ ■■  ■            ■   ■  ■   ■  ■      ■   ■");

	gotoxy(20, 9);
	printf("■  ■■   ■■■■■  ■ ■ ■  ■■■■         ■   ■  ■   ■  ■■■■   ■■■■");

	gotoxy(20, 10);
	printf("■   ■   ■   ■  ■   ■  ■            ■   ■   ■ ■   ■      ■   ■");

	gotoxy(20, 11);
	printf(" ■■■    ■   ■  ■   ■  ■■■■■         ■■■     ■    ■■■■■  ■    ■");



	gotoxy(20, 13);
	if (stat.hungry <= 0) {
		printf("                    [ YOU ARE HUNGRY.. ]\n");
	}
	else {
		printf("                     [ YOU ARE DEAD... ]\n");
	}
	gotoxy(20, 14);
	printf("            >> 아무 키나 누르면 다시 시작합니다 <<\n");
}

void fight(int map[MAP_COL][MAP_ROW], monster* mon) {
	int damage = mon->monster_str - stat.arm;
	if (damage < 0) damage = 0;
	stat.hp -= mon->monster_str;
	mon->monster_hp -= stat.str;


	// 효과음 출력 
	PlaySound(TEXT("hit.wav"), 0, SND_FILENAME | SND_ASYNC);


	// 피격 효과(cmd 창이 붉게 됨)
	fighting = 1;
	textcolor(BLACK, RED1);
	print_map(map,mon);
	Sleep(100);
	fighting = 0;
	textcolor(BLACK, WHITE);
	print_map(map, mon);

	if (mon->monster_hp <= 0 && mon->die == 0) {
		mon->die = 1;
		mon->monster_x = MAP_COL + 1;
		mon->monster_y = MAP_ROW + 1;
		mon->monster_str = 0;
		stat.exp += 30 + rand() % 51;
		if (mon->type == 3) {
			stat.exp += 150 + rand() % 101;
		}
		stat.hungry += 5;
	}
}

int mon_conflict(monster* mon, int x, int y) {
	int i;
	for (i = 0; i < monster_count; i++) {
		if (mon[i].monster_x == x && mon[i].monster_y == y) {
			return 1;
		}
	}
	return 0;
}

void item_create(int map[MAP_COL][MAP_ROW]) {
	int i;

	for (i = 0; i < item_count; i++) {
		do {
			item[i].item_x = rand() % MAP_COL;
			item[i].item_y = rand() % MAP_ROW;
		} while (map[item[i].item_x][item[i].item_y] != 1 || (item[i].item_x == player_x && item[i].item_y == player_y));
		
		item[i].item_value = rand() % 3;
		item[i].use = 0;

		if (i < 2) {
			item[i].item_value = 1;
		}

		// 아이템 종류 
		// 0은 회복약
		// 1은 식량
		// 2는 경험치?
	}
}

void item_use(Item *item) {
	if (item->use == 0) {
		if (item->item_value == 0) {
			// 회복약
			stat.hp += stat.maxhp * 0.3;
			if (stat.hp > stat.maxhp) {
				stat.hp = stat.maxhp;
			}
		}
		else if (item->item_value == 1) {
			// 식량
			stat.hungry += 30;
		}
		else if (item->item_value == 2) {
			// 경험치
			stat.exp += 10 + rand() % 41;
		}
		item->use = 1;

	}

}

void mon_move(int map[MAP_COL][MAP_ROW], monster* mon) {
	int i;
	int k;
	// 몬스터가 이동가능한 방향의 수
	int mon_news_num;
	// 이동한 방향
	int mon_news[4];
	int mon_length[4];
	int min_news;
	int min_length;
	int view_level = 4;


	for (i = 0; i < monster_count; i++) {
		if (mon[i].die == 1)
			continue;
		mon_news_num = 0;
		// 플레이어 시야에 들어오면 몬스터 실제 이동
		if (mon[i].monster_x > player_x - view_level && mon[i].monster_x < player_x + view_level && mon[i].monster_y > player_y - view_level && mon[i].monster_y < player_y + view_level) {
			k = map[mon[i].monster_x + 1][mon[i].monster_y];
			if (k == 1 || k == 10 || k == 11 || k == 12 || k == 15) {
				if (mon_conflict(mon, mon[i].monster_x + 1, mon[i].monster_y) == 0) {
					mon_length[mon_news_num] = (player_x - (mon[i].monster_x + 1)) * (player_x - (mon[i].monster_x + 1)) + (player_y - mon[i].monster_y) * (player_y - mon[i].monster_y);
					mon_news[mon_news_num] = 1;
					mon_news_num++;
				}
			}

			k = map[mon[i].monster_x - 1][mon[i].monster_y];
			if (k == 1 || k == 10 || k == 11 || k == 12 || k == 15) {
				if (mon_conflict(mon, mon[i].monster_x - 1, mon[i].monster_y) == 0) {
					mon_length[mon_news_num] = (player_x - (mon[i].monster_x - 1)) * (player_x - (mon[i].monster_x - 1)) + (player_y - mon[i].monster_y) * (player_y - mon[i].monster_y);
					mon_news[mon_news_num] = 2;
					mon_news_num++;
				}
			}

			k = map[mon[i].monster_x][mon[i].monster_y + 1];
			if (k == 1 || k == 10 || k == 11 || k == 12 || k == 15) {
				if (mon_conflict(mon, mon[i].monster_x, mon[i].monster_y + 1) == 0) {
					mon_length[mon_news_num] = (player_x - mon[i].monster_x) * (player_x - mon[i].monster_x) + (player_y - (mon[i].monster_y + 1)) * (player_y - (mon[i].monster_y + 1));
					mon_news[mon_news_num] = 3;
					mon_news_num++;
				}
			}

			k = map[mon[i].monster_x][mon[i].monster_y - 1];
			if (k == 1 || k == 10 || k == 11 || k == 12 || k == 15) {
				if (mon_conflict(mon, mon[i].monster_x, mon[i].monster_y - 1) == 0) {
					mon_length[mon_news_num] = (player_x - mon[i].monster_x) * (player_x - mon[i].monster_x) + (player_y - (mon[i].monster_y - 1)) * (player_y - (mon[i].monster_y - 1));
					mon_news[mon_news_num] = 4;
					mon_news_num++;
				}
			}
			if (mon_news_num <= 0) {
				continue;
			}
			min_news = mon_news[0];
			min_length = mon_length[0];
			
			for (k = 1; k < mon_news_num; k++) {
				if (min_length > mon_length[k]) {
					min_length = mon_length[k];
					min_news = mon_news[k];
				}
			}

			if (min_length <= 0) {
				fight(map,&mon[i]);
				continue;
			}

			switch (min_news) {
			case 1:
				mon[i].monster_x++;
				break;
			case 2:
				mon[i].monster_x--;
				break;
			case 3:
				mon[i].monster_y++;
				break;
			case 4:
				mon[i].monster_y--;
				break;
			}
		}
		else {
			// 몬스터 이동 안함
		}
	}
}

void levelup(int k) {
	int i;
	int hp;
	for (i = 0; i < k; i++) {
		hp = rand() % 10 + 5;
		stat.maxhp += hp;
		stat.hp += hp;
		stat.arm += 1;
		stat.str += rand() % 10 + 2;
	}
}



int main(int argc, char* argv[]) {
	int ind = 0;
	int minus = 1;



	cls(WHITE, BLACK);
	if (argc == 1) { // 새로운 방식, P1 과 P2를 named pipe 로 연결해서 P2가 요청하면 P1이 BGM을 변경한다.
		// Create a named pipe
		HANDLE pipeHandle1 = CreateNamedPipe(
			TEXT("\\\\.\\pipe\\MyPipe"),        // Pipe name
			PIPE_ACCESS_DUPLEX,                 // Read and write access
			PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT,   // Pipe mode
			1,                                  // Number of instances
			0,                                  // Out buffer size
			0,                                  // In buffer size
			0,                                  // Default timeout
			NULL                                // Security attributes
		);
		if (pipeHandle1 == INVALID_HANDLE_VALUE)
		{
			printf("Failed to create named pipe. Error: %lu\n", GetLastError());
			return 1;
		}
		// P2를 실행시키고 끝날때 까지 기다리지 않는다.
		spawnl(P_NOWAIT, argv[0], argv[0], "gamerun", NULL);
		// Wait for a client to connect
		ConnectNamedPipe(pipeHandle1, NULL);
		// Loop to listen for messages from p2
		while (1) {
			char buffer[256];
			DWORD bytesRead;
			int ret;
			// Read the message from p2
			if ((ret = ReadFile(pipeHandle1, buffer, sizeof(buffer), &bytesRead, NULL))) {
				buffer[bytesRead] = '\0';
				if (strcmp(buffer, "quit") == 0) // P1이 종료되는 경우
					break;
				else if (strcmp(buffer, "no BGM") == 0)
					PlaySound(NULL, 0, 0);// BGM 중지
				else
					PlayBgm(buffer);
			}
			if (ret < 0) {
				gotoxy(0, 0);
				printf("ReadFile error");
				break;
			}
		}
		// Close the named pipe handle
		CloseHandle(pipeHandle1);
		exit(0); // P1 종료
	}
	else { // P2 process (GAME 실행 담당)
		pipeHandle2 = CreateFile(
			TEXT("\\\\.\\pipe\\MyPipe"),       // Pipe name
			GENERIC_WRITE,       // Read and write access
			0,                                  // No sharing
			NULL,                               // Default security attributes
			OPEN_EXISTING,                      // Open an existing pipe
			0,                                  // Default attributes and flags
			NULL                                // No template file
		);
		if (pipeHandle2 == INVALID_HANDLE_VALUE)
		{
			printf("Failed to open named pipe. Error: %lu\n", GetLastError());
			//return 1;
		}
	}

	SendMsg("bgm1.wav");

	int bgm = 1;

	// 게임 시작 화면 출력
	while (1) {
		draw_box(0, 0, MAP_COL * 2, MAP_ROW+2, '*');

		textcolor(GREEN1, WHITE);

		gotoxy(20, 7);
		printf("    ■■■   ■■■  ■   ■ ■■■■■     ■■■■ ■■■■■  ■■■  ■■■■  ■■■■■      \n");
		
		gotoxy(20, 8);
		printf("   ■     ■   ■ ■■ ■■ ■        ■       ■   ■   ■ ■   ■   ■      \n");
		
		gotoxy(20, 9);
		printf("   ■  ■■ ■■■■■ ■ ■ ■ ■■■■      ■■■    ■   ■■■■■ ■■■■    ■      \n");
		
		gotoxy(20, 10);
		printf("   ■   ■ ■   ■ ■   ■ ■            ■   ■   ■   ■ ■  ■    ■      \n");
		
		gotoxy(20, 11);
		printf("    ■■■  ■   ■ ■   ■ ■■■■■     ■■■■   ■   ■   ■ ■   ■   ■      \n");
		
		gotoxy(20, 12);
		printf("                                                              \n");

		textcolor(BLACK, WHITE);


		gotoxy(20, 13);
		printf("                  [ PRESS ANY KEY TO START ]                  \n");

		gotoxy(20, 14);
		printf("               >> 아무 키나 누르면 시작합니다 <<               \n");


		if (kbhit() == 1) {
			char c1;
			c1 = getch();
			// 효과음 재생
			break;
		}
		Sleep(20);
	}
	cls();

	int end = 0;
	int rk;

	while (1) {
		flooor = 0;

		// 플레이어 초기 스탯 설정
		stat.level = 1;
		stat.maxhp = 70;
		stat.hp = 70;
		stat.arm = 5;
		stat.str = 10;
		stat.exp = 0;
		stat.maxexp = 100;
		stat.hungry = 100;

		while (1) {
			room_size = 0;
			flooor++;
			if (end == 1) {
				end = 0;
				break;
			}
			removeCursor();
			srand(time(0));
			int i, j, k, l;
			int try;
			int room_col, room_row;
			int room_x, room_y;
			int rand_blank_col, rand_blank_row;
			int TF = 0;
			int map[MAP_COL][MAP_ROW] = { 0, };
			int connect[20] = { 0, };
			int close_room;
			int this_room;
			int min_length;

			item_count = 5 + rand() % 5;
			// 5~10개의 아이템 생성

			item = (Item*)malloc(sizeof(Item) * item_count);



			monster_count = 5 + rand() % 6;
			// 5~10마리의 몬스터 등장

			monster* mon = (monster*)malloc(sizeof(monster) * (monster_count));

			int success = 0;
			for (try = 0; try < 200 && success < 15; try++) {
				TF = 0;
				room_create(&room_col, &room_row, &room_x, &room_y);
				for (k = -2; k < room_col + 2; k++) {
					for (l = -2; l < room_row + 2; l++) {
						if (room_x + k < 0 || room_y + l < 0) {
							TF = 1;
							break;
						}
						if (room_x + k >= MAP_COL || room_y + l >= MAP_ROW) {
							TF = 1;
							break;
						}
						if (map[room_x + k][room_y + l] == 1) {
							TF = 1;
							break;
						}
					}
					if (TF == 1) break;
				}
				if (TF != 1) {
					success++;
					//맵을 미로에 옮김
					room[room_size].x = room_x;
					room[room_size].y = room_y;
					room[room_size].middle_x = room_x + room_col / 2;
					room[room_size].middle_y = room_y + room_row / 2;
					room[room_size].w = room_col;
					room[room_size].h = room_row;
					room_size++;

					for (k = 0; k < room_col; k++) {
						for (l = 0; l < room_row; l++) {
							if ((l == 0 || l == room_row - 1) && (k == 0)) {
								map[room_x + k][room_y + l] = 5;
							}
							else if ((l == 0 || l == room_row - 1) && (k == 0 || k == room_col - 1)) {
								map[room_x + k][room_y + l] = 6;
							}
							else if (l == 0 || l == room_row - 1) {
								map[room_x + k][room_y + l] = 2;
							}
							else if (k == 0) {
								map[room_x + k][room_y + l] = 3;
							}
							else if (k == room_col - 1) {
								map[room_x + k][room_y + l] = 4;
							}
							else {
								map[room_x + k][room_y + l] = 1;
							}
						}
					}
				}
			}
			this_room = 0;
			close_room = 0;
			connect[0] = 1;
			for (i = 0; i < room_size - 1; i++) {
				min_length = 9999999;
				for (j = 0; j < room_size; j++) {
					if (connect[j] == 0 && min_length > distance(room[this_room], room[j])) {
						min_length = distance(room[this_room], room[j]);
						close_room = j;
					}
				}
				// close_room과 this_room 연결

				link_room(map, room[this_room], room[close_room]);
				connect[close_room] = 1;
				this_room = close_room;
			}

			// 처음 방과 마지막 방 연결
			link_room(map, room[this_room], room[0]);

			// 플레이어, 아이템, 적 생성 
			// 아이템은 각 방에 2~4개? 정도 생성되게 하면 되지 않을까?
			// 적은 미로 값이 1인 곳 중 아무데나 생성시키고 
			// 플레이어 시야에 들어오면 움직이게 하면 될듯?
			// 이동 가능한 방향 확인하고 그 중에서 플레이어와 가장 가까워지는 곳으로 이동

			do {
				player_x = rand() % MAP_COL;
				player_y = rand() % MAP_ROW;
			} while (map[player_x][player_y] != 1);


			do {
				exit_x = rand() % MAP_COL;
				exit_y = rand() % MAP_ROW;
			} while (map[exit_x][exit_y] != 1);

			mon_create(map, mon, 0, 0.6 + (flooor)*0.3);

			if(floor>=3) {
				mon_create(map, mon, monster_count - 1, flooor - 1);
			}

			item_create(map);

			char last_ch;

			int key;
			int wall;
			int before_x;
			int before_y;
			int m;
			int arrow = 0;

			while (1) {
				if (stat.exp >= stat.maxexp) {
					stat.level += stat.exp / stat.maxexp;
					levelup(stat.exp / stat.maxexp);
					stat.exp %= stat.maxexp;
				}
				print_map(map, mon);

				if (stat.hp <= 0 || stat.hungry == 0) {
					gameover();
					end = 1;
					Sleep(500);
					char j = getch();
					if (j == ESC)
						exit(0);
					break;
				}

				before_x = player_x;
				before_y = player_y;

				last_ch = '\0';
				key = getch();
				if (key == '\0') // VS 의 NULL 값은 Error이다.
					continue;
				// ESC 누르면 프로그램 종료
				if (key == ESC) {
					if (bgm == 1) {
						bgm = 0;
						SendMsg("no BGM");
					}
					else {
						bgm = 1;
						SendMsg("bgm1.wav");
					}
				}
				if (key == SPECIAL1 || key == SPECIAL2) { // 만약 특수키
					// 예를 들어 UP key의 경우 0xe0 0x48 두개의 문자가 들어온다.
					key = getch();
					switch (key) {
					case UP:
					case DOWN:
					case LEFT:
					case RIGHT:
						last_ch = key;
						break;
					default:
						break;
					}
				}
				else {
					// 특수 문자가 아니지만 방향키 대신 AWSD  사용하는 경우 처리
					switch (key) {
					case UP2: last_ch = UP;
						break;
					case DOWN2: last_ch = DOWN;
						break;
					case RIGHT2: last_ch = RIGHT;
						break;
					case LEFT2: last_ch = LEFT;
						break;
					default: // 방향이 아니면 멈춘다 --> 1이면 계속 진행
						break;
					}
				}

				switch (last_ch) {
				case UP:
					wall = map[player_x][player_y - 1];
					if (wall == 1 || wall == 10 || wall == 11 || wall == 12 || wall == 15) {
						player_y--;
					}
					break;
				case DOWN:
					wall = map[player_x][player_y + 1];
					if (wall == 1 || wall == 10 || wall == 11 || wall == 12 || wall == 15) {
						player_y++;
					}
					break;
				case LEFT:
					wall = map[player_x - 1][player_y];
					if (wall == 1 || wall == 10 || wall == 11 || wall == 12 || wall == 15) {
						player_x--;
					}
					break;
				case RIGHT:
					wall = map[player_x + 1][player_y];
					if (wall == 1 || wall == 10 || wall == 11 || wall == 12 || wall == 15) {
						player_x++;
					}
					break;
				}

				for (m = 0; m < monster_count; m++) {
					if (mon[m].monster_x == player_x && mon[m].monster_y == player_y) {
						player_x = before_x;
						player_y = before_y;
						fight(map,&mon[m]);
					}
				}
				stat.hungry--;
				if (player_x == exit_x && player_y == exit_y) {

					// 탈출 효과음 출력 
					PlaySound(TEXT("door2.wav"), 0, SND_FILENAME | SND_ASYNC);

					break;
				}

				for (l = 0; l < item_count; l++) {
					if (item[l].item_x == player_x && item[l].item_y == player_y) {
						item_use(&item[l]);
					}
				}

				mon_move(map, mon);

			}
			cls();
		
		}
	}
}
