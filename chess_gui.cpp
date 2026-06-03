// g++ -std=c++17 chess_gui.cpp -o chess_gui.exe -lgdi32 -luser32 -mwindows
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <vector>
#include <memory>
#include <string>
#include <algorithm>

// ООП МОДЕЛЬ
enum class Color     { White, Black, None };
enum class PieceType { King, Queen, Rook, Bishop, Knight, Pawn, Empty };

struct Position {
    int row = -1, col = -1;
    bool isValid() const { return row>=0 && row<8 && col>=0 && col<8; }
    bool operator==(const Position& o) const { return row==o.row && col==o.col; }
};

struct Move {
    Position from, to;
    bool isCastlingKing  = false;
    bool isCastlingQueen = false;
    bool isEnPassant     = false;
    bool isDoublePawn    = false;
    PieceType promo      = PieceType::Empty;
};

// Клас Piece
class Piece {
public:
    Color     color;
    PieceType type;
    bool      hasMoved = false;

    Piece(Color c, PieceType t) : color(c), type(t) {}

    // Unicode-символ фігури
    const wchar_t* symbol() const {
        if (color == Color::White) {
            switch (type) {
                case PieceType::King:   return L"\u2654";
                case PieceType::Queen:  return L"\u2655";
                case PieceType::Rook:   return L"\u2656";
                case PieceType::Bishop: return L"\u2657";
                case PieceType::Knight: return L"\u2658";
                case PieceType::Pawn:   return L"\u2659";
                default: return L" ";
            }
        } else {
            switch (type) {
                case PieceType::King:   return L"\u265A";
                case PieceType::Queen:  return L"\u265B";
                case PieceType::Rook:   return L"\u265C";
                case PieceType::Bishop: return L"\u265D";
                case PieceType::Knight: return L"\u265E";
                case PieceType::Pawn:   return L"\u265F";
                default: return L" ";
            }
        }
    }

    std::shared_ptr<Piece> clone() const {
        auto p = std::make_shared<Piece>(color, type);
        p->hasMoved = hasMoved;
        return p;
    }
};

// Клас Cell
class Cell {
public:
    Position pos;
    std::shared_ptr<Piece> piece;

    Cell() : pos{0,0} {}
    Cell(int r, int c) : pos{r,c} {}

    bool isEmpty()            const { return piece == nullptr; }
    bool hasEnemy(Color mc)   const { return piece && piece->color != mc; }
    bool hasFriend(Color mc)  const { return piece && piece->color == mc; }
};

// Клас Board
class Board {
public:
    Cell     cells[8][8];
    Position enPassantTarget{-1,-1};

    Board() {
        for (int r=0;r<8;r++)
            for (int c=0;c<8;c++)
                cells[r][c] = Cell(r,c);
    }

    Cell&       get(int r, int c)       { return cells[r][c]; }
    const Cell& get(int r, int c) const { return cells[r][c]; }
    Cell&       get(Position p)         { return cells[p.row][p.col]; }

    bool inBounds(int r, int c) const { return r>=0&&r<8&&c>=0&&c<8; }

    Board clone() const {
        Board b;
        b.enPassantTarget = enPassantTarget;
        for (int r=0;r<8;r++)
            for (int c=0;c<8;c++) {
                b.cells[r][c] = Cell(r,c);
                if (cells[r][c].piece)
                    b.cells[r][c].piece = cells[r][c].piece->clone();
            }
        return b;
    }

    void setup() {
        PieceType order[] = {
            PieceType::Rook, PieceType::Knight, PieceType::Bishop,
            PieceType::Queen, PieceType::King,
            PieceType::Bishop, PieceType::Knight, PieceType::Rook
        };
        for (int c=0;c<8;c++) {
            cells[0][c].piece = std::make_shared<Piece>(Color::Black, order[c]);
            cells[1][c].piece = std::make_shared<Piece>(Color::Black, PieceType::Pawn);
            cells[6][c].piece = std::make_shared<Piece>(Color::White, PieceType::Pawn);
            cells[7][c].piece = std::make_shared<Piece>(Color::White, order[c]);
        }
    }
};

// Клас MoveGenerator
class MoveGenerator {
public:
    static std::vector<Move> rawMoves(const Board& board, Position from) {
        std::vector<Move> moves;
        const Cell& cell = board.get(from.row, from.col);
        if (!cell.piece) return moves;
        const Piece& p = *cell.piece;
        Color myColor  = p.color;

        auto addMove = [&](Position to, Move extra={}) {
            if (!to.isValid()) return;
            const Cell& t = board.get(to.row, to.col);
            if (t.hasFriend(myColor)) return;
            Move m; m.from=from; m.to=to;
            m.isCastlingKing=extra.isCastlingKing;
            m.isCastlingQueen=extra.isCastlingQueen;
            m.isEnPassant=extra.isEnPassant;
            m.isDoublePawn=extra.isDoublePawn;
            moves.push_back(m);
        };

        auto slide = [&](int dr, int dc) {
            int nr=from.row+dr, nc=from.col+dc;
            while (board.inBounds(nr,nc)) {
                Position to{nr,nc};
                if (board.get(nr,nc).hasFriend(myColor)) break;
                addMove(to);
                if (board.get(nr,nc).hasEnemy(myColor)) break;
                nr+=dr; nc+=dc;
            }
        };

        if (p.type == PieceType::Pawn) {
            int dir=(myColor==Color::White)?-1:1;
            int startRow=(myColor==Color::White)?6:1;
            Position fwd{from.row+dir, from.col};
            if (fwd.isValid() && board.get(fwd.row,fwd.col).isEmpty()) {
                addMove(fwd);
                if (from.row==startRow) {
                    Position fwd2{from.row+2*dir,from.col};
                    if (board.get(fwd2.row,fwd2.col).isEmpty()) {
                        Move m; m.isDoublePawn=true;
                        addMove(fwd2,m);
                    }
                }
            }
            for (int dc:{-1,1}) {
                Position diag{from.row+dir, from.col+dc};
                if (!diag.isValid()) continue;
                if (board.get(diag.row,diag.col).hasEnemy(myColor)) addMove(diag);
                if (board.enPassantTarget==diag) {
                    Move m; m.isEnPassant=true;
                    addMove(diag,m);
                }
            }
        } else if (p.type==PieceType::Knight) {
            int jumps[][2]={{-2,-1},{-2,1},{-1,-2},{-1,2},{1,-2},{1,2},{2,-1},{2,1}};
            for (auto& j:jumps) addMove({from.row+j[0], from.col+j[1]});
        } else if (p.type==PieceType::Bishop) {
            for (int dr:{-1,1}) for (int dc:{-1,1}) slide(dr,dc);
        } else if (p.type==PieceType::Rook) {
            slide(-1,0); slide(1,0); slide(0,-1); slide(0,1);
        } else if (p.type==PieceType::Queen) {
            for (int dr:{-1,0,1}) for (int dc:{-1,0,1}) if(dr||dc) slide(dr,dc);
        } else if (p.type==PieceType::King) {
            for (int dr:{-1,0,1}) for (int dc:{-1,0,1})
                if(dr||dc) addMove({from.row+dr, from.col+dc});
        }
        return moves;
    }

    static bool isAttacked(const Board& board, Position to, Color attacker) {
        for (int r=0;r<8;r++) for (int c=0;c<8;c++) {
            const Cell& cell=board.get(r,c);
            if (!cell.piece||cell.piece->color!=attacker) continue;
            auto ms=rawMoves(board,{r,c});
            for (auto& m:ms) if(m.to==to) return true;
        }
        return false;
    }

    static bool isInCheck(const Board& board, Color color) {
        Position kp{-1,-1};
        for (int r=0;r<8;r++) for (int c=0;c<8;c++) {
            const Cell& cell=board.get(r,c);
            if (cell.piece&&cell.piece->color==color&&cell.piece->type==PieceType::King)
                kp={r,c};
        }
        if (kp.row<0) return true;
        Color opp=(color==Color::White)?Color::Black:Color::White;
        return isAttacked(board,kp,opp);
    }
};

// Клас GameRules
class GameRules {
public:
    static void applyMove(Board& board, Move& move, PieceType promoChoice=PieceType::Queen) {
        Cell& from=board.get(move.from);
        Cell& to  =board.get(move.to);
        auto  piece=from.piece;
        to.piece=piece; from.piece=nullptr;
        piece->hasMoved=true;
        board.enPassantTarget={-1,-1};

        if (move.isDoublePawn) {
            int dir=(piece->color==Color::White)?-1:1;
            board.enPassantTarget={move.from.row+dir, move.from.col};
        }
        if (move.isEnPassant) {
            int captureRow=(piece->color==Color::White)?move.to.row+1:move.to.row-1;
            board.get(captureRow, move.to.col).piece=nullptr;
        }
        if (move.isCastlingKing) {
            int row=move.from.row;
            board.get(row,5).piece=board.get(row,7).piece;
            board.get(row,7).piece=nullptr;
            board.get(row,5).piece->hasMoved=true;
        }
        if (move.isCastlingQueen) {
            int row=move.from.row;
            board.get(row,3).piece=board.get(row,0).piece;
            board.get(row,0).piece=nullptr;
            board.get(row,3).piece->hasMoved=true;
        }
        if (piece->type==PieceType::Pawn) {
            bool end=(piece->color==Color::White&&move.to.row==0)||
                     (piece->color==Color::Black&&move.to.row==7);
            if (end) piece->type=promoChoice;
        }
    }

    static void addCastlingMoves(const Board& board, Color color, std::vector<Move>& moves) {
        int row=(color==Color::White)?7:0;
        const Cell& kingCell=board.get(row,4);
        if (!kingCell.piece||kingCell.piece->type!=PieceType::King||kingCell.piece->hasMoved) return;
        if (MoveGenerator::isInCheck(board,color)) return;
        Color opp=(color==Color::White)?Color::Black:Color::White;

        const Cell& rkK=board.get(row,7);
        if (rkK.piece&&rkK.piece->type==PieceType::Rook&&!rkK.piece->hasMoved&&
            board.get(row,5).isEmpty()&&board.get(row,6).isEmpty()&&
            !MoveGenerator::isAttacked(board,{row,5},opp)&&
            !MoveGenerator::isAttacked(board,{row,6},opp)) {
            Move m; m.from={row,4}; m.to={row,6}; m.isCastlingKing=true;
            moves.push_back(m);
        }
        const Cell& rkQ=board.get(row,0);
        if (rkQ.piece&&rkQ.piece->type==PieceType::Rook&&!rkQ.piece->hasMoved&&
            board.get(row,1).isEmpty()&&board.get(row,2).isEmpty()&&board.get(row,3).isEmpty()&&
            !MoveGenerator::isAttacked(board,{row,3},opp)&&
            !MoveGenerator::isAttacked(board,{row,2},opp)) {
            Move m; m.from={row,4}; m.to={row,2}; m.isCastlingQueen=true;
            moves.push_back(m);
        }
    }

    static std::vector<Move> legalMoves(const Board& board, Position from) {
        const Cell& cell=board.get(from.row,from.col);
        if (!cell.piece) return {};
        Color color=cell.piece->color;
        auto candidates=MoveGenerator::rawMoves(board,from);
        if (cell.piece->type==PieceType::King) addCastlingMoves(board,color,candidates);
        std::vector<Move> legal;
        for (auto& m:candidates) {
            Board tmp=board.clone();
            applyMove(tmp,m);
            if (!MoveGenerator::isInCheck(tmp,color)) legal.push_back(m);
        }
        return legal;
    }

    static bool hasAnyMoves(const Board& board, Color color) {
        for (int r=0;r<8;r++) for (int c=0;c<8;c++) {
            const Cell& cell=board.get(r,c);
            if (cell.piece&&cell.piece->color==color&&!legalMoves(board,{r,c}).empty())
                return true;
        }
        return false;
    }
};

// Клас ChessGame
struct GameState { Board board; Color turn; int moveNum; };

class ChessGame {
public:
    Board  board;
    Color  turn     = Color::White;
    int    moveNum  = 1;
    bool   gameOver = false;
    std::wstring statusMsg;
    std::vector<GameState> history;

    ChessGame() { reset(); }

    void reset() {
        board=Board(); board.setup();
        turn=Color::White; moveNum=1;
        gameOver=false; statusMsg=L"";
        history.clear();
    }

    bool makeMove(Position from, Position to, PieceType promoChoice=PieceType::Queen) {
        auto legal=GameRules::legalMoves(board,from);
        Move found; bool ok=false;
        for (auto& m:legal) { if(m.to==to){found=m;ok=true;break;} }
        if (!ok) return false;

        history.push_back({board.clone(), turn, moveNum});
        GameRules::applyMove(board, found, promoChoice);
        turn=(turn==Color::White)?Color::Black:Color::White;
        if (turn==Color::Black) moveNum++;
        updateStatus();
        return true;
    }

    bool undo() {
        if (history.empty()) return false;
        auto& s=history.back();
        board=s.board; turn=s.turn; moveNum=s.moveNum;
        gameOver=false; history.pop_back();
        updateStatus();
        return true;
    }

    std::vector<Move> getLegalMoves(Position from) {
        return GameRules::legalMoves(board, from);
    }

    bool needsPromotion(Position from, Position to) const {
        const Cell& fc=board.get(from.row,from.col);
        if (!fc.piece||fc.piece->type!=PieceType::Pawn) return false;
        return (fc.piece->color==Color::White&&to.row==0)||
               (fc.piece->color==Color::Black&&to.row==7);
    }

private:
    void updateStatus() {
        statusMsg=L"";
        bool inCheck =MoveGenerator::isInCheck(board,turn);
        bool hasMoves=GameRules::hasAnyMoves(board,turn);
        if (!hasMoves) {
            gameOver=true;
            if (inCheck) {
                statusMsg=(turn==Color::White)?L"\u0427\u043e\u0440\u043d\u0456 \u043f\u0435\u0440\u0435\u043c\u043e\u0433\u043b\u0438! \u0428\u0430\u0445 \u0456 \u043c\u0430\u0442!":
                                               L"\u0411\u0456\u043b\u0456 \u043f\u0435\u0440\u0435\u043c\u043e\u0433\u043b\u0438! \u0428\u0430\u0445 \u0456 \u043c\u0430\u0442!";
            } else {
                statusMsg=L"\u041f\u0430\u0442! \u041d\u0456\u0447\u0438\u044f.";
            }
        } else if (inCheck) {
            statusMsg=(turn==Color::White)?L"\u0428\u0430\u0445 \u0431\u0456\u043b\u043e\u043c\u0443 \u043a\u043e\u0440\u043e\u043b\u044e!":
                                           L"\u0428\u0430\u0445 \u0447\u043e\u0440\u043d\u043e\u043c\u0443 \u043a\u043e\u0440\u043e\u043b\u044e!";
        }
    }
};

// GUI
static ChessGame  g_game;
static Position   g_selected{-1,-1};
static std::vector<Move> g_legalMoves;
static HWND       g_hwnd = nullptr;
static bool       g_promoWaiting = false;
static Position   g_promoFrom, g_promoTo;

// Розміри
static const int CELL  = 72;  
static const int BOARD = CELL*8;
static const int MARGIN_LEFT  = 24;
static const int MARGIN_TOP   = 50;
static const int SIDE_W       = 200;

// Кольори
static const COLORREF CLR_LIGHT      = RGB(240, 217, 181);
static const COLORREF CLR_DARK       = RGB(181, 136, 99);
static const COLORREF CLR_SELECT     = RGB(246, 246, 105);
static const COLORREF CLR_POSSIBLE   = RGB(100, 200, 100);
static const COLORREF CLR_LASTMOVE   = RGB(205, 210, 106);
static const COLORREF CLR_CHECK      = RGB(255,  80,  80);
static const COLORREF CLR_BG         = RGB( 40,  40,  38);
static const COLORREF CLR_TEXT_LIGHT = RGB(255, 255, 255);
static const COLORREF CLR_TEXT_DARK  = RGB(255, 255, 255);
static const COLORREF CLR_BTN        = RGB( 70,  70,  68);
static const COLORREF CLR_BTN_TXT    = RGB(220, 200, 170);

static Position g_lastMoveFrom{-1,-1}, g_lastMoveTo{-1,-1};

// Знаходження короля під шахом
static Position getCheckKingPos() {
    if (!MoveGenerator::isInCheck(g_game.board, g_game.turn)) return {-1,-1};
    for (int r=0;r<8;r++) for (int c=0;c<8;c++) {
        const Cell& cell=g_game.board.get(r,c);
        if (cell.piece&&cell.piece->color==g_game.turn&&cell.piece->type==PieceType::King)
            return {r,c};
    }
    return {-1,-1};
}

// Малювання однієї клітинки та фігури
static void DrawCell(HDC hdc, int r, int c, HFONT hfont) {
    int x = MARGIN_LEFT + c*CELL;
    int y = MARGIN_TOP  + r*CELL;
    RECT rc{x, y, x+CELL, y+CELL};

    // Фон клітинки
    bool light = (r+c)%2==0;
    COLORREF bg = light ? CLR_LIGHT : CLR_DARK;

    // Підсвічування
    Position pos{r,c};
    Position checkKing = getCheckKingPos();
    if (pos==checkKing)
        bg=CLR_CHECK;
    else if (g_selected.isValid() && pos==g_selected)
        bg=CLR_SELECT;
    else if ((pos==g_lastMoveFrom||pos==g_lastMoveTo) && g_lastMoveFrom.isValid())
        bg=CLR_LASTMOVE;

    HBRUSH br=CreateSolidBrush(bg);
    FillRect(hdc, &rc, br);
    DeleteObject(br);

    // Точка можливого ходу
    bool isPossible=false;
    for (auto& m:g_legalMoves) if(m.to==pos){isPossible=true;break;}
    if (isPossible) {
        const Cell& cell=g_game.board.get(r,c);
        if (cell.isEmpty()) {
            HBRUSH dotBr=CreateSolidBrush(CLR_POSSIBLE);
            HBRUSH old=(HBRUSH)SelectObject(hdc,dotBr);
            SelectObject(hdc,GetStockObject(NULL_PEN));
            int cx=x+CELL/2, cy=y+CELL/2, rad=12;
            Ellipse(hdc,cx-rad,cy-rad,cx+rad,cy+rad);
            SelectObject(hdc,old);
            DeleteObject(dotBr);
        } else {
            HPEN pen=CreatePen(PS_SOLID,4,CLR_POSSIBLE);
            HPEN oldP=(HPEN)SelectObject(hdc,pen);
            SelectObject(hdc,GetStockObject(NULL_BRUSH));
            Rectangle(hdc,x+2,y+2,x+CELL-2,y+CELL-2);
            SelectObject(hdc,oldP);
            DeleteObject(pen);
        }
    }

    // Фігура
    const Cell& cell=g_game.board.get(r,c);
    if (cell.piece) {
        HFONT old=(HFONT)SelectObject(hdc, hfont);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, cell.piece->color==Color::White ? RGB(80,50,20) : RGB(180,160,130));
        RECT shadow{x+3, y+3, x+CELL+3, y+CELL+3};
        DrawTextW(hdc, cell.piece->symbol(), -1, &shadow, DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        SetTextColor(hdc, cell.piece->color==Color::White ? RGB(255,255,255) : RGB(20,20,20));
        DrawTextW(hdc, cell.piece->symbol(), -1, &rc, DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        SelectObject(hdc, old);
    }
}

static void DrawBoard(HDC hdc) {
    RECT full{MARGIN_LEFT-4, MARGIN_TOP-4, MARGIN_LEFT+BOARD+4, MARGIN_TOP+BOARD+4};
    HBRUSH brBorder=CreateSolidBrush(RGB(60,40,20));
    FillRect(hdc,&full,brBorder);
    DeleteObject(brBorder);

    HFONT hfont=CreateFontW(
        CELL-10, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH,
        L"Segoe UI Symbol"
    );

    for (int r=0;r<8;r++) for (int c=0;c<8;c++) DrawCell(hdc,r,c,hfont);
    DeleteObject(hfont);

    // Координати
    HFONT hfSmall=CreateFontW(14,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    SelectObject(hdc,hfSmall);
    SetBkMode(hdc,TRANSPARENT);
    SetTextColor(hdc,CLR_TEXT_LIGHT);

    for (int c=0;c<8;c++) {
        wchar_t ch[2]={(wchar_t)(L'a'+c),0};
        RECT r2{MARGIN_LEFT+c*CELL, MARGIN_TOP+BOARD+2, MARGIN_LEFT+(c+1)*CELL, MARGIN_TOP+BOARD+20};
        DrawTextW(hdc,ch,-1,&r2,DT_CENTER|DT_TOP);
    }
    for (int r=0;r<8;r++) {
        wchar_t ch[2]={(wchar_t)(L'0'+8-r),0};
        RECT r2{MARGIN_LEFT-20, MARGIN_TOP+r*CELL, MARGIN_LEFT, MARGIN_TOP+(r+1)*CELL};
        DrawTextW(hdc,ch,-1,&r2,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
    }
    DeleteObject(hfSmall);
}

static void DrawSidebar(HDC hdc, int winW) {
    int sx = MARGIN_LEFT + BOARD + 20;
    int sy = MARGIN_TOP;

    HFONT hfTitle=CreateFontW(20,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    HFONT hfBody=CreateFontW(15,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");

    SetBkMode(hdc,TRANSPARENT);

    // Заголовок
    SelectObject(hdc,hfTitle);
    SetTextColor(hdc,CLR_TEXT_LIGHT);
    RECT rc{sx, sy, sx+SIDE_W, sy+30};
    DrawTextW(hdc,L"\u0428\u0410\u0425\u0418",-1,&rc,DT_LEFT|DT_TOP);

    sy+=36;

    // Черга ходу
    SelectObject(hdc,hfBody);
    bool isWhite=(g_game.turn==Color::White);
    HBRUSH dotBr=CreateSolidBrush(isWhite?RGB(240,217,181):RGB(30,30,30));
    HPEN dotPen=CreatePen(PS_SOLID,1,RGB(180,160,130));
    SelectObject(hdc,dotBr); SelectObject(hdc,dotPen);
    Ellipse(hdc,sx,sy+2,sx+16,sy+18);
    DeleteObject(dotBr); DeleteObject(dotPen);
    SelectObject(hdc,GetStockObject(NULL_PEN));

    SetTextColor(hdc,CLR_TEXT_LIGHT);
    RECT rcTurn{sx+22, sy, sx+SIDE_W, sy+22};
    std::wstring turnStr = isWhite ?
        L"\u0425\u0456\u0434 \u0431\u0456\u043b\u0438\u0445" :
        L"\u0425\u0456\u0434 \u0447\u043e\u0440\u043d\u0438\u0445";
    DrawTextW(hdc,turnStr.c_str(),-1,&rcTurn,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    sy+=28;

    // Номер ходу
    std::wstring moveStr=L"\u0425\u0456\u0434 "+std::to_wstring(g_game.moveNum);
    RECT rcMove{sx,sy,sx+SIDE_W,sy+20};
    SetTextColor(hdc,RGB(160,140,110));
    DrawTextW(hdc,moveStr.c_str(),-1,&rcMove,DT_LEFT|DT_TOP);
    sy+=30;

    // Статус (шах, мат тощо)
    if (!g_game.statusMsg.empty()) {
        SetTextColor(hdc,g_game.gameOver?RGB(80,200,120):RGB(220,100,60));
        RECT rcSt{sx,sy,sx+SIDE_W,sy+60};
        DrawTextW(hdc,g_game.statusMsg.c_str(),-1,&rcSt,DT_LEFT|DT_TOP|DT_WORDBREAK);
        sy+=65;
    } else {
        sy+=10;
    }

    HPEN sep=CreatePen(PS_SOLID,1,RGB(80,70,60));
    SelectObject(hdc,sep);
    MoveToEx(hdc,sx,sy,nullptr);
    LineTo(hdc,sx+SIDE_W-10,sy);
    DeleteObject(sep);
    sy+=14;

    SetTextColor(hdc,RGB(130,110,80));
    SelectObject(hdc,hfBody);
    std::wstring hint = g_selected.isValid() ?
        L"\u041a\u043b\u0456\u043a\u043d\u0456\u0442\u044c \u043d\u0430 \u043f\u043e\u0437\u043d\u0430\u0447\u0435\u043d\u0443 \u043a\u043b\u0456\u0442\u0438\u043d\u043a\u0443" :
        L"\u041e\u0431\u0435\u0440\u0456\u0442\u044c \u0444\u0456\u0433\u0443\u0440\u0443";
    RECT rcHint{sx,sy,sx+SIDE_W,sy+40};
    DrawTextW(hdc,hint.c_str(),-1,&rcHint,DT_LEFT|DT_TOP|DT_WORDBREAK);

    DeleteObject(hfTitle);
    DeleteObject(hfBody);
}

// Кнопки
struct BtnDef { RECT rc; const wchar_t* text; int id; };
static BtnDef g_btns[2];

static void DrawButtons(HDC hdc) {
    int sx = MARGIN_LEFT+BOARD+20;
    int sy = MARGIN_TOP+BOARD-90;

    HFONT hf=CreateFontW(15,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    SelectObject(hdc,hf);
    SetBkMode(hdc,TRANSPARENT);

    // Кнопка "Нова гра"
    g_btns[0]={{sx,sy,sx+SIDE_W-10,sy+34},L"\u041d\u043e\u0432\u0430 \u0433\u0440\u0430",1};
    // Кнопка "Відмінити"
    g_btns[1]={{sx,sy+42,sx+SIDE_W-10,sy+76},L"\u0412\u0456\u0434\u043c\u0456\u043d\u0438\u0442\u0438 \u0445\u0456\u0434",2};

    for (auto& btn:g_btns) {
        HBRUSH br=CreateSolidBrush(CLR_BTN);
        HPEN   pen=CreatePen(PS_SOLID,1,RGB(100,90,70));
        SelectObject(hdc,br); SelectObject(hdc,pen);
        RoundRect(hdc,btn.rc.left,btn.rc.top,btn.rc.right,btn.rc.bottom,8,8);
        DeleteObject(br); DeleteObject(pen);
        SetTextColor(hdc,CLR_BTN_TXT);
        DrawTextW(hdc,btn.text,-1,&const_cast<RECT&>(btn.rc),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    }
    DeleteObject(hf);
}

// Діалог перетворення пішака
static void ShowPromoDialog(HWND hwnd, Color color) {
    int res=MessageBoxW(hwnd,
        L"\u041e\u0431\u0435\u0440\u0456\u0442\u044c \u0444\u0456\u0433\u0443\u0440\u0443 \u0434\u043b\u044f \u043f\u0435\u0440\u0435\u0442\u0432\u043e\u0440\u0435\u043d\u043d\u044f:\n"
        L"YES = \u0424\u0435\u0440\u0437\u044c\n"
        L"NO  = \u0422\u0443\u0440\u0430\n"
        L"(Cancel = \u0421\u043b\u043e\u043d / \u041a\u0456\u043d\u044c)",
        L"\u041f\u0435\u0440\u0435\u0442\u0432\u043e\u0440\u0435\u043d\u043d\u044f \u043f\u0456\u0448\u0430\u043a\u0430",
        MB_YESNOCANCEL|MB_ICONQUESTION
    );
    PieceType promo=PieceType::Queen;
    if (res==IDNO)     promo=PieceType::Rook;
    else if (res==IDCANCEL) {
        int r2=MessageBoxW(hwnd,
            L"YES = \u0421\u043b\u043e\u043d\nNO = \u041a\u0456\u043d\u044c",
            L"\u041f\u0435\u0440\u0435\u0442\u0432\u043e\u0440\u0435\u043d\u043d\u044f",
            MB_YESNO|MB_ICONQUESTION
        );
        promo=(r2==IDYES)?PieceType::Bishop:PieceType::Knight;
    }
    g_game.makeMove(g_promoFrom, g_promoTo, promo);
    g_lastMoveFrom=g_promoFrom; g_lastMoveTo=g_promoTo;
    g_selected={-1,-1}; g_legalMoves.clear();
    g_promoWaiting=false;
    InvalidateRect(hwnd,nullptr,TRUE);
}

// WndProc
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc=BeginPaint(hwnd,&ps);
        // Double-buffer
        RECT cr; GetClientRect(hwnd,&cr);
        HDC memDC=CreateCompatibleDC(hdc);
        HBITMAP bmp=CreateCompatibleBitmap(hdc,cr.right,cr.bottom);
        SelectObject(memDC,bmp);

        HBRUSH bgBr=CreateSolidBrush(CLR_BG);
        FillRect(memDC,&cr,bgBr);
        DeleteObject(bgBr);

        DrawBoard(memDC);
        DrawSidebar(memDC,cr.right);
        DrawButtons(memDC);

        BitBlt(hdc,0,0,cr.right,cr.bottom,memDC,0,0,SRCCOPY);
        DeleteObject(bmp);
        DeleteDC(memDC);
        EndPaint(hwnd,&ps);
        return 0;
    }
    case WM_LBUTTONDOWN: {
        if (g_game.gameOver) return 0;
        int mx=LOWORD(lp), my=HIWORD(lp);

        for (auto& btn:g_btns) {
            if (mx>=btn.rc.left&&mx<btn.rc.right&&my>=btn.rc.top&&my<btn.rc.bottom) {
                if (btn.id==1) { g_game.reset(); g_selected={-1,-1}; g_legalMoves.clear(); g_lastMoveFrom={-1,-1}; g_lastMoveTo={-1,-1}; }
                else if (btn.id==2) { g_game.undo(); g_selected={-1,-1}; g_legalMoves.clear(); }
                InvalidateRect(hwnd,nullptr,TRUE);
                return 0;
            }
        }

        // Клік на дошку
        int col=(mx-MARGIN_LEFT)/CELL;
        int row=(my-MARGIN_TOP)/CELL;
        if (row<0||row>=8||col<0||col>=8) return 0;
        if (mx<MARGIN_LEFT||my<MARGIN_TOP) return 0;
        Position clicked{row,col};

        if (g_selected.isValid()) {
            bool found=false;
            for (auto& m:g_legalMoves) {
                if (m.to==clicked) { found=true; break; }
            }
            if (found) {
                if (g_game.needsPromotion(g_selected, clicked)) {
                    g_promoFrom=g_selected; g_promoTo=clicked;
                    g_promoWaiting=true;
                    ShowPromoDialog(hwnd, g_game.turn);
                    return 0;
                }
                g_game.makeMove(g_selected, clicked);
                g_lastMoveFrom=g_selected; g_lastMoveTo=clicked;
                g_selected={-1,-1}; g_legalMoves.clear();
                InvalidateRect(hwnd,nullptr,TRUE);
                return 0;
            }
            g_selected={-1,-1}; g_legalMoves.clear();
        }

        const Cell& cell=g_game.board.get(row,col);
        if (cell.piece && cell.piece->color==g_game.turn) {
            g_selected=clicked;
            g_legalMoves=g_game.getLegalMoves(clicked);
        }
        InvalidateRect(hwnd,nullptr,TRUE);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursor(nullptr,IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(CLR_BG);
    wc.lpszClassName = L"ChessWnd";
    wc.hIcon         = LoadIcon(nullptr,IDI_APPLICATION);
    RegisterClassExW(&wc);

    int winW = MARGIN_LEFT + BOARD + SIDE_W + 30;
    int winH = MARGIN_TOP  + BOARD + 40;

    HWND hwnd = CreateWindowExW(0, L"ChessWnd",
        L"\u0428\u0430\u0445\u0438 \u043d\u0430 C++",
        WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,
        CW_USEDEFAULT,CW_USEDEFAULT, winW, winH,
        nullptr,nullptr,hInst,nullptr
    );
    g_hwnd=hwnd;
    ShowWindow(hwnd,nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg,nullptr,0,0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}