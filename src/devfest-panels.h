#pragma once
#include <QOpenGLShaderProgram>
#include <QStringList>
#include <QVector2D>
#include <QVector4D>
#include <algorithm>
#include <array>
#include <cmath>

// Stateless authored gameplay. Every frame is evaluated from one immutable,
// validated replay, so reverse, seeks, multiple canvases and restart agree.
namespace PotatoDevfest {
inline constexpr int boardWidth=10,boardHeight=14;
inline constexpr double period=48.0,firstMove=.5,moveDuration=1.9;
using Board=std::array<int,boardWidth*boardHeight>;
enum class Piece:int {None=0,I=1,O=2,T=3,S=4,Z=5,J=6,L=7};
struct Cell {int x=0,y=0;};
struct Point {double x=0,y=0;};
using Shape=std::array<Cell,4>;
inline Shape shape(Piece piece,int rotation){
    Shape cells{};
    switch(piece){
    case Piece::I:cells={{{0,0},{1,0},{2,0},{3,0}}};break;
    case Piece::O:cells={{{0,0},{1,0},{0,1},{1,1}}};break;
    case Piece::T:cells={{{1,0},{0,1},{1,1},{2,1}}};break;
    case Piece::S:cells={{{1,0},{2,0},{0,1},{1,1}}};break;
    case Piece::Z:cells={{{0,0},{1,0},{1,1},{2,1}}};break;
    case Piece::J:cells={{{0,0},{0,1},{1,1},{2,1}}};break;
    case Piece::L:cells={{{2,0},{0,1},{1,1},{2,1}}};break;
    default:return cells;
    }
    for(int turn=0;turn<(rotation%4+4)%4;++turn){
        int left=9,top=9;
        for(auto &cell:cells){const int x=cell.x;cell.x=-cell.y;cell.y=x;left=std::min(left,cell.x);top=std::min(top,cell.y);}
        for(auto &cell:cells){cell.x-=left;cell.y-=top;}
    }
    return cells;
}
inline bool fits(const Board &board,const Shape &cells,int x,int y){
    for(const auto &cell:cells){const int cx=x+cell.x,cy=y+cell.y;
        if(cx<0||cx>=boardWidth||cy>=boardHeight||cy< -4)return false;
        if(cy>=0&&board[cy*boardWidth+cx]!=0)return false;
    }
    return true;
}
inline int dropY(const Board &board,const Shape &cells,int x){
    int y=-4;if(!fits(board,cells,x,y))return -99;
    while(fits(board,cells,x,y+1))++y;return y;
}
inline int rowCount(int mask){int count=0;for(;mask;mask>>=1)count+=mask&1;return count;}
inline int clearRows(Board &board){
    int mask=0,destination=boardHeight-1;
    for(int row=boardHeight-1;row>=0;--row){
        bool full=true;for(int x=0;x<boardWidth;++x)full&=board[row*boardWidth+x]!=0;
        if(full){mask|=1<<row;continue;}
        for(int x=0;x<boardWidth;++x)board[destination*boardWidth+x]=board[row*boardWidth+x];
        --destination;
    }
    while(destination>=0){for(int x=0;x<boardWidth;++x)board[destination*boardWidth+x]=0;--destination;}
    return mask;
}
struct Move {Piece piece=Piece::None;int rotation=0,x=0;};
inline Move reflectedMove(const Move &move){
    const auto original=shape(move.piece,move.rotation);
    int width=0;for(const auto &cell:original)width=std::max(width,cell.x+1);
    Piece mirrored=move.piece;
    if(mirrored==Piece::J)mirrored=Piece::L;else if(mirrored==Piece::L)mirrored=Piece::J;
    else if(mirrored==Piece::S)mirrored=Piece::Z;else if(mirrored==Piece::Z)mirrored=Piece::S;
    for(int rotation=0;rotation<4;++rotation){
        const auto candidate=shape(mirrored,rotation);bool match=true;
        for(const auto &cell:original){bool found=false;for(const auto &other:candidate)found|=other.x==width-1-cell.x&&other.y==cell.y;match&=found;}
        if(match)return {mirrored,rotation,9-width-move.x};
    }
    return {};
}
struct Step {Board before{},locked{},after{};Move move;int landingY=0,clearMask=0,clearedBefore=0,clearedAfter=0;};
struct Script {std::array<Step,20> steps;bool valid=true;};
inline const Script &script(){
    static const Script replay=[]{
        Script result;Board board{};int lines=0;
        // A nine-column, four-row tiling is built twice (the second reflected).
        // Its open tenth column is then filled by two legal vertical I drops.
        constexpr std::array<Move,9> first{{
            {Piece::I,0,0},{Piece::J,0,6},{Piece::T,0,0},{Piece::O,0,7},{Piece::Z,0,3},
            {Piece::L,2,6},{Piece::T,0,2},{Piece::L,2,0},{Piece::L,3,4}
        }};
        for(int index=0;index<20;++index){
            auto &step=result.steps[index];
            step.move=index<9?first[index]:index<18?reflectedMove(first[index-9]):Move{Piece::I,1,9};
            step.before=board;step.clearedBefore=lines;
            const auto cells=shape(step.move.piece,step.move.rotation);
            step.landingY=dropY(board,cells,step.move.x);
            for(const auto &cell:cells){const int x=step.move.x+cell.x,y=step.landingY+cell.y;
                if(x<0||x>=boardWidth||y<0||y>=boardHeight||board[y*boardWidth+x]!=0){result.valid=false;continue;}
                board[y*boardWidth+x]=int(step.move.piece);
            }
            step.locked=board;step.clearMask=clearRows(board);step.after=board;
            lines+=rowCount(step.clearMask);step.clearedAfter=lines;
        }
        result.valid&=lines==8&&std::all_of(board.begin(),board.end(),[](int value){return value==0;});
        return result;
    }();
    return replay;
}
inline double ease(double low,double high,double value){
    const double x=std::clamp((value-low)/(high-low),0.0,1.0);return x*x*(3-2*x);
}
inline double loopTime(double seconds,double duration=period){
    if(!std::isfinite(seconds))return 0;
    const double remainder=std::fmod(seconds,duration);
    // Canonical microsecond time avoids fmod's different last-bit rounding at
    // an exact authored lock/move boundary after adding or subtracting a loop.
    // This is a clock representation, not frame-dependent simulation.
    const double value=std::round((remainder<0?remainder+duration:remainder)*1000000.0)/1000000.0;
    return value>=duration?0:value;
}
struct Frame {
    Board board{};std::array<Point,4> activeCells{},ghostCells{},nextCells{};
    Piece activePiece=Piece::None,nextPiece=Piece::None;
    bool active=false;int moveIndex=-1,rotation=0,clearMask=0,clearedLines=0;
    double x=3,y=-4,boardOpacity=1,titleOpacity=0,clearPulse=0,landingGlow=0;
};
inline Frame frame(double phase){
    Frame f;const double seconds=loopTime(phase);const auto &replay=script();
    if(!replay.valid)return f;
    f.titleOpacity=ease(39.1,40.4,seconds)*(1-ease(45.8,47.4,seconds));
    f.boardOpacity=1-f.titleOpacity;
    if(seconds<firstMove){f.nextPiece=replay.steps[0].move.piece;}
    else if(seconds>=firstMove+moveDuration*replay.steps.size()){
        f.board=replay.steps.back().after;f.clearedLines=replay.steps.back().clearedAfter;f.moveIndex=int(replay.steps.size());
        f.nextPiece=replay.steps.front().move.piece;
        // Reset the score while the full-width title completely covers the
        // cabinet; the revealed empty opening then joins the next loop exactly.
        if(seconds>=42.0)f.clearedLines=0;
        if(seconds>=47.4)f.moveIndex=-1;
    }else{
        f.moveIndex=std::min(19,int((seconds-firstMove)/moveDuration));
        const auto &step=replay.steps[f.moveIndex];const double local=seconds-firstMove-f.moveIndex*moveDuration;
        f.board=step.before;f.clearedLines=step.clearedBefore;
        f.activePiece=step.move.piece;f.active=local<1.30;
        f.rotation=step.move.rotation==2?(local<.25?0:local<.36?1:2):local<.30?0:step.move.rotation;
        f.x=3+(step.move.x-3)*ease(.40,.72,local);
        f.y=local<.18?-4+4*ease(0,.18,local):step.landingY*std::pow(std::clamp((local-.72)/.58,0.0,1.0),1.75);
        const auto cells=shape(step.move.piece,f.rotation),ghost=shape(step.move.piece,step.move.rotation);
        for(int i=0;i<4;++i){f.activeCells[i]={f.x+cells[i].x,f.y+cells[i].y};f.ghostCells[i]={double(step.move.x+ghost[i].x),double(step.landingY+ghost[i].y)};}
        if(local>=1.30){f.board=step.locked;f.landingGlow=std::exp(-(local-1.30)*7.0);}
        if(step.clearMask&&local>=1.38&&local<1.74){f.clearMask=step.clearMask;f.clearPulse=std::sin((local-1.38)/.36*3.141592653589793);}
        if(local>=1.74){f.board=step.after;f.clearedLines=step.clearedAfter;}
        if(f.moveIndex+1<int(replay.steps.size()))f.nextPiece=replay.steps[f.moveIndex+1].move.piece;
    }
    if(f.nextPiece!=Piece::None){const auto cells=shape(f.nextPiece,0);for(int i=0;i<4;++i)f.nextCells[i]={double(cells[i].x),double(cells[i].y)};}
    return f;
}

struct Title {std::array<int,64> words{};std::array<int,2> lengths{};};
inline std::array<int,7> glyphRows(QChar letter){
    // Original compact 5x7 display alphabet, uploaded only as bounded integer
    // uniforms. Two lines stay centered independently of the playing well.
    switch(letter.toLatin1()){
    case 'A':return {14,17,17,31,17,17,17};case 'B':return {30,17,17,30,17,17,30};
    case 'C':return {14,17,16,16,16,17,14};case 'D':return {30,17,17,17,17,17,30};
    case 'E':return {31,16,16,30,16,16,31};case 'F':return {31,16,16,30,16,16,16};
    case 'G':return {14,17,16,23,17,17,15};case 'H':return {17,17,17,31,17,17,17};
    case 'I':return {31,4,4,4,4,4,31};case 'J':return {7,2,2,2,18,18,12};
    case 'K':return {17,18,20,24,20,18,17};case 'L':return {16,16,16,16,16,16,31};
    case 'M':return {17,27,21,21,17,17,17};case 'N':return {17,25,25,21,19,19,17};
    case 'O':return {14,17,17,17,17,17,14};case 'P':return {30,17,17,30,16,16,16};
    case 'Q':return {14,17,17,17,21,18,13};case 'R':return {30,17,17,30,20,18,17};
    case 'S':return {15,16,16,14,1,1,30};case 'T':return {31,4,4,4,4,4,4};
    case 'U':return {17,17,17,17,17,17,14};case 'V':return {17,17,17,17,17,10,4};
    case 'W':return {17,17,17,21,21,27,17};case 'X':return {17,17,10,4,10,17,17};
    case 'Y':return {17,17,10,4,4,4,4};case 'Z':return {31,1,2,4,8,16,31};
    case '0':return {14,17,19,21,25,17,14};case '1':return {4,12,4,4,4,4,14};
    case '2':return {14,17,1,2,4,8,31};case '3':return {30,1,1,14,1,1,30};
    case '4':return {2,6,10,18,31,2,2};case '5':return {31,16,16,30,1,1,30};
    case '6':return {14,16,16,30,17,17,14};case '7':return {31,1,2,4,8,8,8};
    case '8':return {14,17,17,14,17,17,14};case '9':return {14,17,17,15,1,1,14};
    case '-':return {0,0,0,31,0,0,0};case '.':return {0,0,0,0,0,12,12};
    case '!':return {4,4,4,4,4,0,4};case ':':return {0,4,4,0,4,4,0};
    case '&':return {12,18,20,8,21,18,13};case '+':return {0,4,4,31,4,4,0};
    case ' ':return {};default:return {14,17,1,2,4,0,4};
    }
}
inline Title encodeTitle(const QString &text){
    QString clean=text.left(2048).toUpper().replace(QChar('/'),QChar('\n'));
    QStringList lines=clean.split(QChar('\n'),Qt::SkipEmptyParts);
    for(auto &line:lines)line=line.simplified().left(16);
    lines.removeAll(QString());
    if(lines.isEmpty())lines={QStringLiteral("DEVFEST"),QStringLiteral("2026")};
    Title result;
    for(int line=0;line<std::min(2,int(lines.size()));++line){
        result.lengths[line]=int(lines[line].size());
        for(int letter=0;letter<result.lengths[line];++letter){
            const auto rows=glyphRows(lines[line][letter]);const int index=(line*16+letter)*2;
            for(int row=0;row<7;++row)for(int column=0;column<5;++column){
                const int bit=row*5+column;if((rows[row]>>(4-column))&1)result.words[index+bit/20]|=1<<(bit%20);
            }
        }
    }
    return result;
}
} // namespace PotatoDevfest

inline void potatoDevfestUniforms(QOpenGLShaderProgram &program,int pattern,double phase,const QString &title){
    if(pattern!=28)return;
    const auto frame=PotatoDevfest::frame(phase);
    program.setUniformValueArray("dfBoard",frame.board.data(),int(frame.board.size()));
    program.setUniformValue("dfActiveType",frame.active?int(frame.activePiece):0);
    program.setUniformValue("dfNextType",int(frame.nextPiece));
    program.setUniformValue("dfClearRows",frame.clearMask);
    program.setUniformValue("dfClearedLines",frame.clearedLines);
    program.setUniformValue("dfGame",QVector4D(float(frame.boardOpacity),float(frame.titleOpacity),float(frame.clearPulse),float(frame.landingGlow)));
    std::array<QVector2D,4> active{},ghost{},next{};
    for(int i=0;i<4;++i){active[i]=QVector2D(float(frame.activeCells[i].x),float(frame.activeCells[i].y));ghost[i]=QVector2D(float(frame.ghostCells[i].x),float(frame.ghostCells[i].y));next[i]=QVector2D(float(frame.nextCells[i].x),float(frame.nextCells[i].y));}
    program.setUniformValueArray("dfActiveCells",active.data(),4);
    program.setUniformValueArray("dfGhostCells",ghost.data(),4);
    program.setUniformValueArray("dfNextCells",next.data(),4);
    // Avoid re-encoding unchanged title text. GPU state is still set for each
    // surface, since editor/output canvases and different titles can alternate.
    static thread_local QString cachedText;
    static thread_local PotatoDevfest::Title cachedTitle=PotatoDevfest::encodeTitle(QString());
    if(cachedText!=title){cachedText=title;cachedTitle=PotatoDevfest::encodeTitle(title);}
    program.setUniformValueArray("dfTitleGlyphs",cachedTitle.words.data(),int(cachedTitle.words.size()));
    program.setUniformValue("dfTitleLengths",QVector2D(float(cachedTitle.lengths[0]),float(cachedTitle.lengths[1])));
}
