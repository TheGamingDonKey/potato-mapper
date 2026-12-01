#include "devfest-panels.h"
#include <QCoreApplication>
#include <cmath>
#include <iostream>
#include <limits>
#include <set>
#include <stdexcept>

using namespace PotatoDevfest;
static int checks=0;
static void check(bool value,const char *label){
    if(!value)throw std::runtime_error(label);
    ++checks;std::cout<<"PASS "<<label<<'\n';
}
static int occupied(const Board &board){int n=0;for(int cell:board)n+=cell!=0;return n;}
static bool same(const Frame &a,const Frame &b){
    if(a.board!=b.board||a.active!=b.active||a.activePiece!=b.activePiece||a.nextPiece!=b.nextPiece
       ||a.moveIndex!=b.moveIndex||a.rotation!=b.rotation||a.clearMask!=b.clearMask||a.clearedLines!=b.clearedLines)return false;
    const auto close=[](double x,double y){return std::abs(x-y)<1e-9;};
    if(!close(a.x,b.x)||!close(a.y,b.y)||!close(a.boardOpacity,b.boardOpacity)||!close(a.titleOpacity,b.titleOpacity)
       ||!close(a.clearPulse,b.clearPulse)||!close(a.landingGlow,b.landingGlow))return false;
    for(int i=0;i<4;++i)if(!close(a.activeCells[i].x,b.activeCells[i].x)||!close(a.activeCells[i].y,b.activeCells[i].y)
       ||!close(a.ghostCells[i].x,b.ghostCells[i].x)||!close(a.ghostCells[i].y,b.ghostCells[i].y))return false;
    return true;
}
int main(int argc,char **argv){
    QCoreApplication app(argc,argv);
    try{
        const auto &sequence=script();
        check(sequence.valid,"authored replay validates before rendering");
        check(sequence.steps.size()==20,"twenty authored pieces form the complete game");
        Board board{};std::set<int> kinds;int clears=0,rows=0,peak=0;
        for(const auto &step:sequence.steps){
            kinds.insert(int(step.move.piece));
            if(board!=step.before)throw std::runtime_error("snapshot continuity");
            const auto cells=shape(step.move.piece,step.move.rotation);
            if(!fits(board,cells,step.move.x,step.landingY)||fits(board,cells,step.move.x,step.landingY+1))throw std::runtime_error("drop is not the legal floor");
            for(int y=-4;y<=step.landingY;++y)if(!fits(board,cells,step.move.x,y))throw std::runtime_error("piece tunneled through the stack");
            Board locked=board;
            for(const auto &cell:cells){const int x=step.move.x+cell.x,y=step.landingY+cell.y;
                if(x<0||x>=boardWidth||y<0||y>=boardHeight||locked[y*boardWidth+x]!=0)throw std::runtime_error("invalid lock");
                locked[y*boardWidth+x]=int(step.move.piece);
            }
            if(locked!=step.locked)throw std::runtime_error("locked snapshot differs from four legal cells");
            peak=std::max(peak,occupied(locked));
            const int mask=clearRows(locked);
            if(mask!=step.clearMask||locked!=step.after)throw std::runtime_error("row-clear snapshot mismatch");
            const int removed=rowCount(mask);if(removed){++clears;rows+=removed;}
            if(occupied(step.after)!=occupied(step.before)+4-removed*boardWidth)throw std::runtime_error("cell conservation failed");
            board=step.after;
        }
        check(kinds.size()==7,"all seven piece silhouettes appear");
        check(peak>=72,"recovery builds a substantial eight-row stack");
        check(clears==2&&rows==8,"two genuine four-row clears remove eight full rows");
        check(occupied(board)==0,"last legal clear returns to an empty board");
        bool sawRotation=false,sawSteering=false,sawLanding=false,sawClear=false,sawTitle=false;
        for(int tick=0;tick<48*120;++tick){
            const double t=tick/120.0;const auto f=frame(t);
            if(!same(f,frame(t+period))||!same(f,frame(t-period))){std::cerr<<"Replay mismatch at "<<t<<" seconds\n";throw std::runtime_error("positive or negative replay differs");}
            if(f.boardOpacity<0||f.boardOpacity>1||f.titleOpacity<0||f.titleOpacity>1)throw std::runtime_error("invalid opacity");
            sawRotation|=f.active&&f.rotation!=0;sawSteering|=f.active&&std::abs(f.x-3)>1;
            sawLanding|=f.landingGlow>.5;sawClear|=f.clearPulse>.5;sawTitle|=f.titleOpacity>.99;
            if(f.active){
                const auto cells=shape(f.activePiece,f.rotation);
                // Test every grid cell crossed by continuous movement, not only its rounded destination.
                for(int x:std::array<int,2>{int(std::floor(f.x)),int(std::ceil(f.x))})
                    for(int y:std::array<int,2>{int(std::floor(f.y)),int(std::ceil(f.y))})
                        if(!fits(f.board,cells,x,y))throw std::runtime_error("visible motion crosses an occupied or out-of-bounds cell");
            }
            if(f.titleOpacity>.001&&occupied(f.board)!=0)throw std::runtime_error("title hides an uncleared board");
        }
        check(sawRotation&&sawSteering&&sawLanding&&sawClear&&sawTitle,"replay contains positioning, rotation, landing, clears and title");
        check(same(frame(0),frame(period))&&same(frame(-period),frame(0)),"exact restart and negative-period boundary match");
        check(same(frame(47.999),frame(0)),"empty cabinet and next-piece preview settle before the loop boundary");
        check(same(frame(std::numeric_limits<double>::quiet_NaN()),frame(0)),"non-finite clock safely evaluates the opening");
        check(same(frame(12.75),frame(12.75)),"evaluation order cannot accumulate gameplay state");
        check(occupied(frame(40).board)==0&&frame(42).titleOpacity>.99,"title follows the final empty board");
        const auto title=encodeTitle(QStringLiteral("DEVFEST / 2026"));
        check(title.lengths[0]==7&&title.lengths[1]==4,"default title uses two full-width lines");
        check(title.words[0]!=0&&title.words[32]!=0,"both title lines contain actual glyphs");
        const auto bounded=encodeTitle(QString(400,QChar('W'))+QStringLiteral(" / ")+QString(400,QChar('8')));
        check(bounded.lengths[0]==16&&bounded.lengths[1]==16,"custom title is bounded to sixteen characters per line");
        const auto fallback=encodeTitle(QStringLiteral("   /   "));
        check(fallback.words==title.words,"empty custom title restores the readable default");
        std::cout<<"DevFest blocks: "<<checks<<" checks passed; 5,760 replay samples verified.\n";return 0;
    }catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
