// mfc_demo.cpp : 定义应用程序的入口点。
//

#include "framework.h"
#include "mfc_demo.h"
#include <vector>
#include <set>
#include <time.h>

#define MAX_LOADSTRING 100
#define CELL_SIZE 50
#define MIN_BOARD_SIZE 5
#define MAX_BOARD_SIZE 15
#define MIN_TYPES 3
#define MAX_TYPES 8

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];

static int g_boardWidth = 8;
static int g_boardHeight = 8;
static int g_numTypes = 5;
static std::vector<std::vector<int>> g_board;
static std::set<std::pair<int, int>> g_matchedTiles;
static bool g_showMatchEffect = false;
static int g_selectedRow = -1;
static int g_selectedCol = -1;
static bool g_gameInitialized = false;
static int g_score = 0;

#define ANIMATION_DELAY 400
#define FLASH_COUNT 4

ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    SettingsDlg(HWND, UINT, WPARAM, LPARAM);

void InitGame();
void GenerateBoard();
bool FindMatches();
void RemoveMatchedTiles();
void DropTiles();
void FillEmptySpaces();
bool HasPossibleMoves();
void DrawBoard(HDC hdc, HWND hWnd);
void SwapTiles(int row1, int col1, int row2, int col2);
bool IsAdjacent(int row1, int col1, int row2, int col2);
COLORREF GetTileColor(int type);
void GetBoardOffset(HWND hWnd, int& offsetX, int& offsetY);
void ShowMatchEffectAndWait(HWND hWnd);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    srand((unsigned int)time(NULL));

    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_MFCDEMO, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    if (!InitInstance(hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_MFCDEMO));

    MSG msg;

    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    return (int) msg.wParam;
}

ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MFCDEMO));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_MFCDEMO);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance;

   int windowWidth = g_boardWidth * CELL_SIZE + 100;
   int windowHeight = g_boardHeight * CELL_SIZE + 150;

   HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, 0, windowWidth, windowHeight, nullptr, nullptr, hInstance, nullptr);

   if (!hWnd)
   {
      return FALSE;
   }

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   InitGame();

   return TRUE;
}

void InitGame()
{
    g_board.resize(g_boardHeight);
    for (int i = 0; i < g_boardHeight; i++)
    {
        g_board[i].resize(g_boardWidth, 0);
    }
    
    GenerateBoard();
    g_selectedRow = -1;
    g_selectedCol = -1;
    g_score = 0;
    g_gameInitialized = true;
}

void GenerateBoard()
{
    bool hasMatches = true;
    int attempts = 0;
    
    while (hasMatches && attempts < 1000)
    {
        for (int row = 0; row < g_boardHeight; row++)
        {
            for (int col = 0; col < g_boardWidth; col++)
            {
                g_board[row][col] = (rand() % g_numTypes) + 1;
            }
        }
        
        hasMatches = false;
        for (int row = 0; row < g_boardHeight; row++)
        {
            for (int col = 0; col < g_boardWidth; col++)
            {
                int type = g_board[row][col];
                if (type == 0) continue;
                
                if (col >= 2 && g_board[row][col-1] == type && g_board[row][col-2] == type)
                {
                    hasMatches = true;
                    break;
                }
                
                if (row >= 2 && g_board[row-1][col] == type && g_board[row-2][col] == type)
                {
                    hasMatches = true;
                    break;
                }
                
                if (row >= 2 && col >= 2 && g_board[row-1][col-1] == type && g_board[row-2][col-2] == type)
                {
                    hasMatches = true;
                    break;
                }
                
                if (row >= 2 && col < g_boardWidth - 2 && g_board[row-1][col+1] == type && g_board[row-2][col+2] == type)
                {
                    hasMatches = true;
                    break;
                }
            }
            if (hasMatches) break;
        }
        attempts++;
    }
}

bool FindMatches()
{
    g_matchedTiles.clear();
    
    for (int row = 0; row < g_boardHeight; row++)
    {
        for (int col = 0; col < g_boardWidth - 2; col++)
        {
            int type = g_board[row][col];
            if (type == 0) continue;
            
            int count = 1;
            while (col + count < g_boardWidth && g_board[row][col + count] == type)
            {
                count++;
            }
            
            if (count >= 3)
            {
                for (int i = 0; i < count; i++)
                {
                    g_matchedTiles.insert({row, col + i});
                }
            }
        }
    }
    
    for (int col = 0; col < g_boardWidth; col++)
    {
        for (int row = 0; row < g_boardHeight - 2; row++)
        {
            int type = g_board[row][col];
            if (type == 0) continue;
            
            int count = 1;
            while (row + count < g_boardHeight && g_board[row + count][col] == type)
            {
                count++;
            }
            
            if (count >= 3)
            {
                for (int i = 0; i < count; i++)
                {
                    g_matchedTiles.insert({row + i, col});
                }
            }
        }
    }
    
    for (int row = 0; row < g_boardHeight - 2; row++)
    {
        for (int col = 0; col < g_boardWidth - 2; col++)
        {
            int type = g_board[row][col];
            if (type == 0) continue;
            
            int count = 1;
            while (row + count < g_boardHeight && col + count < g_boardWidth && 
                   g_board[row + count][col + count] == type)
            {
                count++;
            }
            
            if (count >= 3)
            {
                for (int i = 0; i < count; i++)
                {
                    g_matchedTiles.insert({row + i, col + i});
                }
            }
        }
    }
    
    for (int row = 0; row < g_boardHeight - 2; row++)
    {
        for (int col = 2; col < g_boardWidth; col++)
        {
            int type = g_board[row][col];
            if (type == 0) continue;
            
            int count = 1;
            while (row + count < g_boardHeight && col - count >= 0 && 
                   g_board[row + count][col - count] == type)
            {
                count++;
            }
            
            if (count >= 3)
            {
                for (int i = 0; i < count; i++)
                {
                    g_matchedTiles.insert({row + i, col - i});
                }
            }
        }
    }
    
    return !g_matchedTiles.empty();
}

void RemoveMatchedTiles()
{
    if (g_matchedTiles.empty())
    {
        return;
    }
    
    g_score += (int)g_matchedTiles.size() * 10;
    
    for (auto& pos : g_matchedTiles)
    {
        g_board[pos.first][pos.second] = 0;
    }
    
    g_matchedTiles.clear();
}

void ShowMatchEffectAndWait(HWND hWnd)
{
    if (g_matchedTiles.empty())
    {
        return;
    }
    
    for (int i = 0; i < FLASH_COUNT; i++)
    {
        g_showMatchEffect = true;
        InvalidateRect(hWnd, NULL, TRUE);
        UpdateWindow(hWnd);
        Sleep(ANIMATION_DELAY);
        
        g_showMatchEffect = false;
        InvalidateRect(hWnd, NULL, TRUE);
        UpdateWindow(hWnd);
        Sleep(ANIMATION_DELAY / 2);
    }
}

void DropTiles()
{
    for (int col = 0; col < g_boardWidth; col++)
    {
        int writePos = g_boardHeight - 1;
        for (int row = g_boardHeight - 1; row >= 0; row--)
        {
            if (g_board[row][col] != 0)
            {
                if (row != writePos)
                {
                    g_board[writePos][col] = g_board[row][col];
                    g_board[row][col] = 0;
                }
                writePos--;
            }
        }
    }
}

void FillEmptySpaces()
{
    for (int col = 0; col < g_boardWidth; col++)
    {
        for (int row = 0; row < g_boardHeight; row++)
        {
            if (g_board[row][col] == 0)
            {
                g_board[row][col] = (rand() % g_numTypes) + 1;
            }
        }
    }
}

bool HasPossibleMoves()
{
    for (int row = 0; row < g_boardHeight; row++)
    {
        for (int col = 0; col < g_boardWidth; col++)
        {
            if (col < g_boardWidth - 1)
            {
                SwapTiles(row, col, row, col + 1);
                
                for (int r = 0; r < g_boardHeight; r++)
                {
                    for (int c = 0; c < g_boardWidth - 2; c++)
                    {
                        int type = g_board[r][c];
                        if (type != 0 && g_board[r][c+1] == type && g_board[r][c+2] == type)
                        {
                            SwapTiles(row, col, row, col + 1);
                            return true;
                        }
                    }
                }
                
                for (int c = 0; c < g_boardWidth; c++)
                {
                    for (int r = 0; r < g_boardHeight - 2; r++)
                    {
                        int type = g_board[r][c];
                        if (type != 0 && g_board[r+1][c] == type && g_board[r+2][c] == type)
                        {
                            SwapTiles(row, col, row, col + 1);
                            return true;
                        }
                    }
                }
                
                SwapTiles(row, col, row, col + 1);
            }
            
            if (row < g_boardHeight - 1)
            {
                SwapTiles(row, col, row + 1, col);
                
                for (int r = 0; r < g_boardHeight; r++)
                {
                    for (int c = 0; c < g_boardWidth - 2; c++)
                    {
                        int type = g_board[r][c];
                        if (type != 0 && g_board[r][c+1] == type && g_board[r][c+2] == type)
                        {
                            SwapTiles(row, col, row + 1, col);
                            return true;
                        }
                    }
                }
                
                for (int c = 0; c < g_boardWidth; c++)
                {
                    for (int r = 0; r < g_boardHeight - 2; r++)
                    {
                        int type = g_board[r][c];
                        if (type != 0 && g_board[r+1][c] == type && g_board[r+2][c] == type)
                        {
                            SwapTiles(row, col, row + 1, col);
                            return true;
                        }
                    }
                }
                
                SwapTiles(row, col, row + 1, col);
            }
        }
    }
    
    return false;
}

void SwapTiles(int row1, int col1, int row2, int col2)
{
    if (row1 >= 0 && row1 < g_boardHeight && col1 >= 0 && col1 < g_boardWidth &&
        row2 >= 0 && row2 < g_boardHeight && col2 >= 0 && col2 < g_boardWidth)
    {
        int temp = g_board[row1][col1];
        g_board[row1][col1] = g_board[row2][col2];
        g_board[row2][col2] = temp;
    }
}

bool IsAdjacent(int row1, int col1, int row2, int col2)
{
    int rowDiff = abs(row1 - row2);
    int colDiff = abs(col1 - col2);
    return (rowDiff == 1 && colDiff == 0) || (rowDiff == 0 && colDiff == 1);
}

COLORREF GetTileColor(int type)
{
    switch (type)
    {
    case 1: return RGB(255, 0, 0);
    case 2: return RGB(0, 255, 0);
    case 3: return RGB(0, 0, 255);
    case 4: return RGB(255, 255, 0);
    case 5: return RGB(255, 0, 255);
    case 6: return RGB(0, 255, 255);
    case 7: return RGB(255, 128, 0);
    case 8: return RGB(128, 0, 255);
    default: return RGB(128, 128, 128);
    }
}

void GetBoardOffset(HWND hWnd, int& offsetX, int& offsetY)
{
    RECT rect;
    GetClientRect(hWnd, &rect);
    int boardWidth = g_boardWidth * CELL_SIZE;
    int boardHeight = g_boardHeight * CELL_SIZE;
    offsetX = (rect.right - rect.left - boardWidth) / 2;
    offsetY = (rect.bottom - rect.top - boardHeight) / 2 + 20;
}

void DrawBoard(HDC hdc, HWND hWnd)
{
    if (!g_gameInitialized) return;
    
    int offsetX, offsetY;
    GetBoardOffset(hWnd, offsetX, offsetY);
    
    for (int row = 0; row < g_boardHeight; row++)
    {
        for (int col = 0; col < g_boardWidth; col++)
        {
            int x = offsetX + col * CELL_SIZE;
            int y = offsetY + row * CELL_SIZE;
            
            bool isMatched = g_showMatchEffect && (g_matchedTiles.find({row, col}) != g_matchedTiles.end());
            
            HBRUSH hBrush;
            if (g_board[row][col] > 0)
            {
                hBrush = CreateSolidBrush(GetTileColor(g_board[row][col]));
            }
            else
            {
                hBrush = CreateSolidBrush(RGB(240, 240, 240));
            }
            
            RECT cellRect;
            cellRect.left = x + 2;
            cellRect.top = y + 2;
            cellRect.right = x + CELL_SIZE - 2;
            cellRect.bottom = y + CELL_SIZE - 2;
            
            FillRect(hdc, &cellRect, hBrush);
            DeleteObject(hBrush);
            
            if (isMatched)
            {
                HPEN hPen = CreatePen(PS_SOLID, 6, RGB(255, 255, 0));
                HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
                HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
                
                Rectangle(hdc, x, y, x + CELL_SIZE, y + CELL_SIZE);
                
                HPEN hXPen = CreatePen(PS_SOLID, 4, RGB(255, 0, 0));
                SelectObject(hdc, hXPen);
                
                MoveToEx(hdc, x + 5, y + 5, NULL);
                LineTo(hdc, x + CELL_SIZE - 5, y + CELL_SIZE - 5);
                
                MoveToEx(hdc, x + CELL_SIZE - 5, y + 5, NULL);
                LineTo(hdc, x + 5, y + CELL_SIZE - 5);
                
                SelectObject(hdc, hOldBrush);
                SelectObject(hdc, hOldPen);
                DeleteObject(hPen);
                DeleteObject(hXPen);
            }
            else if (g_board[row][col] > 0)
            {
                FrameRect(hdc, &cellRect, (HBRUSH)GetStockObject(BLACK_BRUSH));
            }
            
            if (g_selectedRow == row && g_selectedCol == col)
            {
                HPEN hPen = CreatePen(PS_SOLID, 3, RGB(0, 0, 0));
                HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
                
                Rectangle(hdc, x, y, x + CELL_SIZE, y + CELL_SIZE);
                
                SelectObject(hdc, hOldPen);
                DeleteObject(hPen);
            }
        }
    }
    
    WCHAR scoreText[64];
    swprintf_s(scoreText, L"得分: %d", g_score);
    SetTextAlign(hdc, TA_LEFT | TA_TOP);
    TextOut(hdc, 10, 10, scoreText, (int)wcslen(scoreText));
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            switch (wmId)
            {
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;
            case IDM_SETTINGS:
                if (DialogBox(hInst, MAKEINTRESOURCE(IDD_SETTINGS), hWnd, SettingsDlg) == IDOK)
                {
                    RECT rect;
                    GetWindowRect(hWnd, &rect);
                    int windowWidth = g_boardWidth * CELL_SIZE + 100;
                    int windowHeight = g_boardHeight * CELL_SIZE + 150;
                    MoveWindow(hWnd, rect.left, rect.top, windowWidth, windowHeight, TRUE);
                    
                    InitGame();
                    InvalidateRect(hWnd, NULL, TRUE);
                }
                break;
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            DrawBoard(hdc, hWnd);
            EndPaint(hWnd, &ps);
        }
        break;
    case WM_LBUTTONDOWN:
        {
            if (!g_gameInitialized) break;
            
            int xPos = LOWORD(lParam);
            int yPos = HIWORD(lParam);
            
            int offsetX, offsetY;
            GetBoardOffset(hWnd, offsetX, offsetY);
            
            int col = (xPos - offsetX) / CELL_SIZE;
            int row = (yPos - offsetY) / CELL_SIZE;
            
            if (row >= 0 && row < g_boardHeight && col >= 0 && col < g_boardWidth)
            {
                if (g_selectedRow == -1 || g_selectedCol == -1)
                {
                    g_selectedRow = row;
                    g_selectedCol = col;
                }
                else
                {
                    if (IsAdjacent(g_selectedRow, g_selectedCol, row, col))
                    {
                        SwapTiles(g_selectedRow, g_selectedCol, row, col);
                        
                        bool hasMatches = FindMatches();
                        
                        if (hasMatches)
                        {
                            ShowMatchEffectAndWait(hWnd);
                            RemoveMatchedTiles();
                            
                            InvalidateRect(hWnd, NULL, TRUE);
                            UpdateWindow(hWnd);
                            Sleep(ANIMATION_DELAY);
                            
                            while (true)
                            {
                                DropTiles();
                                FillEmptySpaces();
                                InvalidateRect(hWnd, NULL, TRUE);
                                UpdateWindow(hWnd);
                                Sleep(ANIMATION_DELAY);
                                
                                hasMatches = FindMatches();
                                if (hasMatches)
                                {
                                    ShowMatchEffectAndWait(hWnd);
                                    RemoveMatchedTiles();
                                    InvalidateRect(hWnd, NULL, TRUE);
                                    UpdateWindow(hWnd);
                                }
                                else
                                {
                                    break;
                                }
                            }
                            
                            if (!HasPossibleMoves())
                            {
                                MessageBox(hWnd, L"没有可移动的步骤了！游戏结束。", L"提示", MB_OK | MB_ICONINFORMATION);
                            }
                        }
                        else
                        {
                            SwapTiles(g_selectedRow, g_selectedCol, row, col);
                        }
                        
                        g_selectedRow = -1;
                        g_selectedCol = -1;
                    }
                    else
                    {
                        g_selectedRow = row;
                        g_selectedCol = col;
                    }
                }
                InvalidateRect(hWnd, NULL, TRUE);
            }
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

INT_PTR CALLBACK SettingsDlg(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        {
            WCHAR buffer[16];
            swprintf_s(buffer, L"%d", g_boardWidth);
            SetDlgItemText(hDlg, IDC_WIDTH, buffer);
            
            swprintf_s(buffer, L"%d", g_boardHeight);
            SetDlgItemText(hDlg, IDC_HEIGHT, buffer);
            
            swprintf_s(buffer, L"%d", g_numTypes);
            SetDlgItemText(hDlg, IDC_TYPES, buffer);
        }
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDOK:
            {
                WCHAR buffer[16];
                GetDlgItemText(hDlg, IDC_WIDTH, buffer, 16);
                int width = _wtoi(buffer);
                
                GetDlgItemText(hDlg, IDC_HEIGHT, buffer, 16);
                int height = _wtoi(buffer);
                
                GetDlgItemText(hDlg, IDC_TYPES, buffer, 16);
                int types = _wtoi(buffer);
                
                if (width < MIN_BOARD_SIZE || width > MAX_BOARD_SIZE ||
                    height < MIN_BOARD_SIZE || height > MAX_BOARD_SIZE ||
                    types < MIN_TYPES || types > MAX_TYPES)
                {
                    WCHAR errorMsg[128];
                    swprintf_s(errorMsg, L"请输入有效的值：\n宽度: %d-%d\n高度: %d-%d\n图形种类: %d-%d",
                        MIN_BOARD_SIZE, MAX_BOARD_SIZE,
                        MIN_BOARD_SIZE, MAX_BOARD_SIZE,
                        MIN_TYPES, MAX_TYPES);
                    MessageBox(hDlg, errorMsg, L"输入错误", MB_OK | MB_ICONERROR);
                    return (INT_PTR)FALSE;
                }
                
                g_boardWidth = width;
                g_boardHeight = height;
                g_numTypes = types;
                
                EndDialog(hDlg, IDOK);
                return (INT_PTR)TRUE;
            }
        case IDCANCEL:
            EndDialog(hDlg, IDCANCEL);
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}
