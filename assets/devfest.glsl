// Original DevFest panel artwork. Appended to patterns.frag; no second main.
// Paint accumulates premultiplied coverage, then returns straight alpha for the
// existing mapper compositor. Empty space has exactly zero colour and alpha.
const float dfPi=3.141592653589793,dfTau=6.283185307179586;
uniform int dfBoard[140];
uniform int dfActiveType,dfNextType,dfClearRows,dfClearedLines;
uniform vec2 dfActiveCells[4],dfGhostCells[4],dfNextCells[4];
uniform vec4 dfGame; // board, title, row-clear pulse, landing pulse
uniform int dfTitleGlyphs[64];
uniform vec2 dfTitleLengths;

float dfEase(float a,float b,float t){float x=clamp((t-a)/(b-a),0.0,1.0);return x*x*(3.0-2.0*x);}
float dfMask(float d){float aa=max(fwidth(d),.00055);return 1.0-smoothstep(-aa,aa,d);}
float dfBox(vec2 p,vec2 halfSize,float radius){return boxDistance(p,halfSize-vec2(radius))-radius;}
float dfSegment(vec2 p,vec2 a,vec2 b){vec2 v=b-a;return length(p-a-v*clamp(dot(p-a,v)/max(dot(v,v),.000001),0.0,1.0));}
float dfEllipse(vec2 p,vec2 r){return (length(p/r)-1.0)*min(r.x,r.y);}
float dfTriangle(vec2 p,vec2 a,vec2 b,vec2 c){
    vec2 ab=b-a,bc=c-b,ca=a-c;float side=sign(ab.x*(c.y-a.y)-ab.y*(c.x-a.x));
    return max(max(dot(p-a,normalize(vec2(ab.y,-ab.x)))*side,dot(p-b,normalize(vec2(bc.y,-bc.x)))*side),dot(p-c,normalize(vec2(ca.y,-ca.x)))*side);
}
void dfPaint(inout vec4 ink,float d,vec3 pigment,float opacity){
    float a=dfMask(d)*clamp(opacity,0.0,1.0);ink.rgb=ink.rgb*(1.0-a)+pigment*a;ink.a=a+ink.a*(1.0-a);
}
void dfPaint(inout vec4 ink,float d,vec3 pigment){dfPaint(ink,d,pigment,1.0);}
void dfLine(inout vec4 ink,vec2 p,vec2 a,vec2 b,float width,vec3 pigment,float alpha){dfPaint(ink,dfSegment(p,a,b)-width,pigment,alpha);}
void dfGlow(inout vec4 ink,vec2 p,vec2 radii,vec3 pigment,float power){
    float q=dot(p/radii,p/radii);float a=exp(-q*2.0)*(1.0-smoothstep(3.0,5.0,q))*power;
    ink.rgb=ink.rgb*(1.0-a)+pigment*a;ink.a=a+ink.a*(1.0-a);
}
vec4 dfStraight(vec4 ink){return ink.a>.000001?vec4(clamp(ink.rgb/ink.a,0.0,1.0),clamp(ink.a,0.0,1.0)):vec4(0.0);}
vec3 dfBlockColour(int kind){
    if(kind==1)return vec3(.19,.86,.98);if(kind==2)return vec3(1.0,.77,.25);
    if(kind==3)return vec3(.66,.40,.96);if(kind==4)return vec3(.35,.89,.59);
    if(kind==5)return vec3(1.0,.35,.40);if(kind==6)return vec3(.26,.47,.96);
    return vec3(1.0,.54,.23);
}
void dfBrick(inout vec4 ink,vec2 p,int kind,float strength){
    vec3 c=dfBlockColour(kind)*strength;
    dfPaint(ink,dfBox(p,vec2(.463),.055),c*.48);
    dfPaint(ink,dfBox(p-vec2(0,-.035),vec2(.381,.359),.025),c);
    dfPaint(ink,boxDistance(p-vec2(0,-.355),vec2(.328,.029)),mix(c,vec3(1.0),.35));
    dfPaint(ink,boxDistance(p-vec2(.344,.015),vec2(.024,.292)),c*.73);
}
float dfDigit(vec2 p,int digit){
    const int segments[10]=int[10](63,6,91,79,102,109,125,7,127,111);
    int bits=segments[clamp(digit,0,9)];float d=10.0;
    if((bits&1)!=0)d=min(d,boxDistance(p-vec2(0,-.034),vec2(.015,.003)));
    if((bits&2)!=0)d=min(d,boxDistance(p-vec2(.018,-.017),vec2(.003,.013)));
    if((bits&4)!=0)d=min(d,boxDistance(p-vec2(.018,.017),vec2(.003,.013)));
    if((bits&8)!=0)d=min(d,boxDistance(p-vec2(0,.034),vec2(.015,.003)));
    if((bits&16)!=0)d=min(d,boxDistance(p-vec2(-.018,.017),vec2(.003,.013)));
    if((bits&32)!=0)d=min(d,boxDistance(p-vec2(-.018,-.017),vec2(.003,.013)));
    if((bits&64)!=0)d=min(d,boxDistance(p,vec2(.015,.003)));
    return d;
}
void dfTitleLine(inout vec4 ink,vec2 p,vec2 extent,int line,float alpha){
    int count=int(line==0?dfTitleLengths.x:dfTitleLengths.y);if(count<1)return;
    float pixel=min(.037,.86*extent.x/float(count*6-1));
    float baseline=dfTitleLengths.y<1.0?0.0:(line==0?-.145:.125);
    vec2 g=(p-vec2(0,baseline))/pixel+vec2(float(count*6-1)*.5,3.5);
    if(g.x<0.0||g.x>=float(count*6-1)||g.y<0.0||g.y>=7.0)return;
    ivec2 cell=ivec2(floor(g));int letter=cell.x/6,column=cell.x%6;if(column==5)return;
    int bit=cell.y*5+column,word=(line*16+letter)*2+bit/20;
    if(((dfTitleGlyphs[word]>>(bit%20))&1)==0)return;
    vec3 pigment=line==0?vec3(.66,.96,1.0):vec3(1.0,.70,.31);
    float d=boxDistance(fract(g)-.5,vec2(.455));
    dfPaint(ink,d,pigment,alpha);
    dfPaint(ink,max(d,fract(g).y-.22),mix(pigment,vec3(1),.5),alpha*.55);
}
vec4 dfBlocks(vec2 p,vec2 extent,float scale){
    vec4 ink=vec4(0);vec2 q=p/scale;
    if(dfGame.x>.0001&&abs(q.x)<.41&&abs(q.y)<.48){
        // The arcade cabinet is the intentional rectangular subject.
        dfPaint(ink,dfBox(q,vec2(.375,.442),.028),vec3(.065,.16,.22));
        dfPaint(ink,dfBox(q-vec2(0,-.003),vec2(.359,.425),.021),vec3(.017,.039,.067));
        dfPaint(ink,dfBox(q-vec2(-.065,.034),vec2(.263,.365),.009),vec3(.13,.30,.37));
        dfPaint(ink,boxDistance(q-vec2(-.065,.034),vec2(.252,.352)),vec3(.004,.011,.023));
        float detail=clamp((density-4.0)/76.0,0.0,1.0);
        float rowLamp=floor((q.x+.31)/.049);
        vec2 lamp=q-vec2(-.286+rowLamp*.049,-.389);
        if(rowLamp>=0.0&&rowLamp<12.0)
            dfPaint(ink,dfBox(lamp,vec2(.015,.006),.002),mix(vec3(.10,.23,.29),vec3(.25,.86,.96),step(rowLamp,3.0+detail*9.0)));
        vec2 well=(q-vec2(-.315,-.316))/.05;
        if(all(greaterThanEqual(well,vec2(0)))&&all(lessThan(well,vec2(10,14)))){
            ivec2 cell=ivec2(floor(well));vec2 local=fract(well)-.5;
            dfPaint(ink,length(abs(local)-vec2(.5))-.022,vec3(.12,.25,.31),.14+.33*detail);
            int block=dfBoard[cell.y*10+cell.x];
            if(dfActiveType>0){
                for(int i=0;i<4;++i){vec2 ghost=well-dfGhostCells[i]-.5;
                    dfPaint(ink,abs(boxDistance(ghost,vec2(.425)))-.024,dfBlockColour(dfActiveType),.12+.20*detail);
                }
            }
            if(block>0)dfBrick(ink,local,block,.91);
            if(dfActiveType>0)for(int i=0;i<4;++i)dfBrick(ink,well-dfActiveCells[i]-.5,dfActiveType,1.0);
            if((dfClearRows&(1<<cell.y))!=0){
                float sweep=.63+.37*cos(well.x*.31-dfGame.z*dfPi);
                dfPaint(ink,boxDistance(local,vec2(.46)),vec3(.85,1.0,1.0),dfGame.z*sweep*(.55+.35*flow));
            }
            dfPaint(ink,abs(well.y-13.94)-.04,vec3(.30,.93,1.0),dfGame.w*flow*.85);
        }
        dfPaint(ink,dfBox(q-vec2(.278,-.16),vec2(.065,.093),.01),vec3(.006,.018,.032));
        if(dfNextType>0){vec2 next=(q-vec2(.240,-.205))/.024;
            for(int i=0;i<4;++i)dfBrick(ink,next-dfNextCells[i]-.5,dfNextType,.84);
        }
        dfPaint(ink,dfDigit(q-vec2(.252,.032),dfClearedLines/10),vec3(.28,.91,.90));
        dfPaint(ink,dfDigit(q-vec2(.307,.032),dfClearedLines%10),vec3(.28,.91,.90));
        for(int i=0;i<8;++i){
            vec2 led=q-vec2(.277,.122+float(i)*.027);
            vec3 pigment=i<dfClearedLines?vec3(.37,.94,.71):vec3(.07,.20,.23);
            dfPaint(ink,dfBox(led,vec2(.037,.006),.003),pigment);
        }
        dfPaint(ink,dfBox(q-vec2(-.065,.412),vec2(.214,.004),.002),vec3(.25,.62,.71));
        ink*=dfGame.x;
    }
    if(dfGame.y>.0001){
        dfTitleLine(ink,p,extent,0,dfGame.y);dfTitleLine(ink,p,extent,1,dfGame.y);
        float stroke=dfGame.y*(.70+.13*cos(dfTau*mod(phase,48.0)/48.0));
        dfLine(ink,p,vec2(-.37*extent.x,.335),vec2(.37*extent.x,.335),.003,vec3(.20,.65,.76),stroke);
        for(int i=0;i<3;++i)dfPaint(ink,boxDistance(p-vec2((float(i)-1.0)*.037,-.325),vec2(.009)),dfBlockColour(i*2+1),dfGame.y);
    }
    return dfStraight(ink);
}

float dfSeed(vec2 p){return fract(sin(dot(p,vec2(17.37,63.71)))*4378.353);}
void dfBuilding(inout vec4 ink,vec2 p,vec2 centre,vec2 halfSize,float index,float cycle,float signal){
    vec2 q=p-centre;float outline=boxDistance(q,halfSize);
    vec3 face=mix(vec3(.035,.095,.18),vec3(.075,.19,.26),fract(index*.37));
    dfPaint(ink,outline,face);
    dfPaint(ink,max(outline,-q.x-halfSize.x*.26),face*1.27);
    dfPaint(ink,boxDistance(q-vec2(0,-halfSize.y),vec2(halfSize.x,.003)),vec3(.24,.43,.52));
    if(abs(q.x)<halfSize.x-.007&&abs(q.y)<halfSize.y-.013){
        vec2 grid=(q+halfSize)/vec2(.023,.029);vec2 cell=floor(grid),local=fract(grid)-.5;
        float seed=dfSeed(cell+vec2(index*4.1,index*1.3));
        float amount=.22+.64*clamp(density/80.0,0.0,1.0);
        float lit=1.0-smoothstep(amount-.04,amount+.04,seed);
        float shimmer=.82+.18*cos(cycle*2.0+seed*dfTau);
        float pulse=signal*exp(-pow((p.y-(.24-signal*.45))/.10,2.0));
        vec3 light=mix(vec3(.80,.51,.27),vec3(.31,.88,.94),pulse);
        dfPaint(ink,boxDistance(local,vec2(.19,.24)),light*(.55+.32*shimmer),lit*.89);
    }
}
vec4 dfToronto(vec2 p,float seconds){
    vec4 ink=vec4(0);float cycle=seconds/40.0*dfTau;
    float signal=dfEase(2.0,15.5,seconds)*(1.0-dfEase(18.0,21.0,seconds));
    vec2 deck=vec2(-.115,-.226);
    float sweep=dfEase(18.0,21.0,seconds)*(1.0-dfEase(31.0,35.0,seconds));
    float target=mix(-.40,.41,dfEase(18.0,32.0,seconds));
    float reach=.07+.13*flow;
    dfPaint(ink,dfTriangle(p,deck,vec2(target-reach,.423),vec2(target+reach,.423)),vec3(.20,.64,.79),sweep*(.08+.12*flow));
    // A stepped waterfront skyline; silhouettes and windows are separate paint.
    const float xs[8]=float[8](-.392,-.300,-.217,.025,.105,.205,.300,.392);
    const float widths[8]=float[8](.046,.040,.033,.044,.039,.046,.040,.034);
    const float heights[8]=float[8](.116,.191,.133,.154,.261,.213,.155,.111);
    for(int i=0;i<8;++i){float h=heights[i];
        dfBuilding(ink,p,vec2(xs[i],.258-h),vec2(widths[i],h),float(i),cycle,signal);
        if(i==4||i==5)dfPaint(ink,boxDistance(p-vec2(xs[i],.258-2.0*h-.012),vec2(widths[i]*.65,.012)),vec3(.12,.25,.32));
    }
    // CN Tower: tapered concrete legs, a broad glazed observation deck, sky pod
    // and long antenna retain a recognisable silhouette at projection scale.
    dfPaint(ink,dfTriangle(p,vec2(-.140,.265),vec2(-.090,.265),vec2(-.115,-.242)),vec3(.59,.69,.73));
    dfPaint(ink,dfTriangle(p,vec2(-.127,.265),vec2(-.101,.265),vec2(-.112,-.206)),vec3(.23,.41,.49));
    dfLine(ink,p,vec2(-.117,.254),vec2(-.115,-.220),.003,vec3(.82,.85,.76),.78);
    dfPaint(ink,dfEllipse(p-deck,vec2(.065,.022)),vec3(.76,.80,.72));
    dfPaint(ink,dfEllipse(p-(deck+vec2(0,-.005)),vec2(.059,.010)),vec3(.07,.18,.25));
    for(int i=0;i<7;++i){float x=-.161+float(i)*.0153;
        dfPaint(ink,boxDistance(p-vec2(x,-.231),vec2(.0048,.0048)),mix(vec3(.63,.77,.72),vec3(.38,1.0,.98),signal));
    }
    dfPaint(ink,dfEllipse(p-vec2(-.115,-.250),vec2(.035,.008)),vec3(.74,.78,.73));
    dfLine(ink,p,vec2(-.115,-.254),vec2(-.115,-.414),.0038,vec3(.72,.80,.84),1.0);
    dfPaint(ink,dfEllipse(p-vec2(-.115,-.302),vec2(.013,.010)),vec3(.55,.71,.76));
    dfLine(ink,p,vec2(-.115,-.414),vec2(-.115,-.441),.0022,vec3(.87,.47,.39),1.0);
    dfGlow(ink,p-vec2(-.115,-.442),vec2(.016),vec3(1.0,.27,.19),.42+.18*cos(cycle*4.0));
    dfPaint(ink,length(p-vec2(-.115,-.442))-.0033,vec3(1.0,.51,.40));
    // The low stadium dome and street grid anchor the tower at the waterline.
    float dome=max(dfEllipse(p-vec2(-.239,.252),vec2(.079,.034)),p.y-.252);
    dfPaint(ink,dome,vec3(.24,.43,.50));
    dfPaint(ink,max(abs(dfEllipse(p-vec2(-.239,.252),vec2(.066,.029)))-.002,p.y-.251),vec3(.56,.68,.68));
    dfLine(ink,p,vec2(-.442,.267),vec2(.438,.267),.005,vec3(.14,.37,.44),1.0);
    dfLine(ink,p,vec2(-.442,.285),vec2(.438,.285),.0025,vec3(.25,.58,.61),.85);
    for(int i=0;i<9;++i){float x=-.40+float(i)*.10;dfLine(ink,p,vec2(x,.268),vec2(x+.018,.286),.002,vec3(.22,.53,.60),.8);}
    // The authored signal climbs the grid, a building and the observation deck.
    float travel=clamp((seconds-2.0)/16.0,0.0,1.0)*4.0;
    vec2 pulse;
    if(travel<1.0)pulse=mix(vec2(-.43,.285),vec2(-.30,.285),dfEase(0.0,1.0,travel));
    else if(travel<2.0)pulse=mix(vec2(-.30,.285),vec2(-.30,.015),dfEase(1.0,2.0,travel));
    else if(travel<3.0)pulse=mix(vec2(-.30,.015),vec2(-.115,.015),dfEase(2.0,3.0,travel));
    else pulse=mix(vec2(-.115,.015),deck,dfEase(3.0,4.0,travel));
    float pulseAlpha=dfEase(1.8,2.7,seconds)*(1.0-dfEase(17.8,19.2,seconds));
    dfGlow(ink,p-pulse,vec2(.025),vec3(.18,.93,.98),pulseAlpha*.70);
    dfPaint(ink,dfBox(p-pulse,vec2(.0065),.001),vec3(.75,1.0,.98),pulseAlpha);
    dfGlow(ink,p-deck,vec2(.085,.037),vec3(.18,.86,.97),sweep*.46);
    // Finite horizontal water ribbons leave open black space between ripples.
    for(int i=0;i<5;++i){float row=float(i),y=.317+row*.030;
        float wave=.0035*flow*sin(p.x*28.0-cycle*2.0+row*1.7);
        float span=.436-row*.027;
        float d=max(abs(p.y-y-wave)-(.0025+.001*float(i==0)),abs(p.x+.008*sin(cycle+row))-span);
        vec3 lake=mix(vec3(.07,.29,.43),vec3(.13,.50,.62),row/5.0);
        dfPaint(ink,d,lake,.82);
        float reflection=max(abs(p.x+.115-.005*sin(row*2.1+cycle))-(.016+row*.006),abs(p.y-y-wave)-.0038);
        dfPaint(ink,reflection,mix(vec3(.30,.52,.57),vec3(.33,.88,.90),sweep),.72);
    }
    float moon=max(length(p-vec2(.353,-.302))-.026,-(length(p-vec2(.362,-.310))-.025));
    dfPaint(ink,moon,vec3(.83,.82,.66),.88);
    return dfStraight(ink);
}

// Large vector glyphs retain mechanical sign legibility without microtext.
float dfFlapGlyph(vec2 p,int glyph){
    float d=10.0;
    if(glyph==0||glyph==2){float signX=glyph==0?-1.0:1.0;
        d=min(dfSegment(p,vec2(-signX*.050,-.080),vec2(signX*.050,0)),dfSegment(p,vec2(signX*.050,0),vec2(-signX*.050,.080)))-.010;
    }else if(glyph==1)d=dfSegment(p,vec2(.041,-.095),vec2(-.041,.095))-.011;
    else if(glyph==3||glyph==5){float signX=glyph==3?1.0:-1.0;vec2 q=p*vec2(signX,1.0);
        d=min(min(dfSegment(q,vec2(.045,-.092),vec2(.009,-.092)),dfSegment(q,vec2(.009,-.092),vec2(.009,-.035))),
              min(dfSegment(q,vec2(.009,-.035),vec2(-.023,0)),dfSegment(q,vec2(-.023,0),vec2(.009,.035))));
        d=min(d,min(dfSegment(q,vec2(.009,.035),vec2(.009,.092)),dfSegment(q,vec2(.009,.092),vec2(.045,.092))))-.009;
    }else if(glyph==4)d=min(boxDistance(p-vec2(0,-.028),vec2(.055,.010)),boxDistance(p-vec2(0,.028),vec2(.055,.010)));
    else if(glyph==6){
        d=dfSegment(p,vec2(-.046,-.094),vec2(-.046,.094));
        d=min(d,dfSegment(p,vec2(-.046,-.090),vec2(.018,-.090)));
        d=min(d,dfSegment(p,vec2(.018,-.090),vec2(.047,-.067)));
        d=min(d,dfSegment(p,vec2(.047,-.067),vec2(.047,-.019)));
        d=min(d,dfSegment(p,vec2(.047,-.019),vec2(.018,.004)));
        d=min(d,dfSegment(p,vec2(.018,.004),vec2(-.046,.004)));
        d=min(d,dfSegment(p,vec2(-.005,.005),vec2(.053,.094)))-.010;
    }else if(glyph==7){
        d=min(dfSegment(p,vec2(-.049,-.094),vec2(-.049,.043)),dfSegment(p,vec2(.049,-.094),vec2(.049,.043)));
        d=min(d,max(abs(length(p-vec2(0,.043))-.049),.043-p.y))-.010;
    }else if(glyph==8){
        d=min(min(dfSegment(p,vec2(-.048,-.094),vec2(-.048,.094)),dfSegment(p,vec2(.048,-.094),vec2(.048,.094))),dfSegment(p,vec2(-.048,-.094),vec2(.048,.094)))-.010;
    }else if(glyph==9)d=abs(dfBox(p,vec2(.051,.094),.025))-.010;
    else d=min(min(dfSegment(p,vec2(-.032,-.060),vec2(.005,-.094)),dfSegment(p,vec2(.005,-.094),vec2(.005,.094))),dfSegment(p,vec2(-.034,.094),vec2(.043,.094)))-.010;
    return d;
}
int dfFlapCode(int stage,int index){
    if(stage==0)return index;if(stage==1)return index+3;if(stage==2)return index+6;
    return index==1?9:10;
}
vec4 dfCompiler(vec2 p,float seconds){
    vec4 ink=vec4(0);float cycle=seconds/24.0*dfTau;
    float success=dfEase(16.2,17.5,seconds)*(1.0-dfEase(20.7,22.0,seconds));
    float tiles=1.0-dfEase(16.0,17.2,seconds)*(1.0-dfEase(21.2,22.2,seconds));
    int stage=int(floor(seconds/4.0));int target=stage==5?0:min(stage,3),previous=stage==5?3:max(0,min(stage-1,3));
    float local=stage==5?seconds-22.0:mod(seconds,4.0);
    for(int i=0;i<3;++i){
        float index=float(i),flip=dfEase(.18*index,.72+.18*index+.18*flow,local);
        // The suspended housings retain a small, loop-periodic mechanical sway
        // between flips. Flow therefore controls visible motion in the holds,
        // as well as the larger hinge flourish while a leaf turns.
        float flourish=flow*(.026*sin(flip*dfPi)*(i==1?-1.0:1.0)
                           +.012*sin(cycle*2.0+index*.8));
        vec2 q=rotatePoint(p-vec2((index-1.0)*.297,0),flourish);
        vec4 tile=vec4(0);
        dfPaint(tile,dfBox(q,vec2(.139,.224),.014),vec3(.20,.32,.34));
        dfPaint(tile,dfBox(q,vec2(.129,.211),.010),vec3(.018,.030,.039));
        dfPaint(tile,dfBox(q-vec2(0,-.101),vec2(.117,.093),.005),vec3(.11,.16,.18));
        dfPaint(tile,dfBox(q-vec2(0,.101),vec2(.117,.093),.005),vec3(.076,.119,.145));
        vec3 letter=i==1?vec3(1.0,.77,.39):vec3(.73,.94,.91);
        bool turning=flip>.00001&&flip<.99999;
        int settled=flip<.5?previous:target;
        dfPaint(tile,max(dfFlapGlyph(q,dfFlapCode(turning?target:settled,i)),q.y+.004),letter);
        dfPaint(tile,max(dfFlapGlyph(q,dfFlapCode(turning?previous:settled,i)),-q.y+.004),letter*.88);
        if(turning){
            float folded=max(abs(cos(flip*dfPi)),.008),side=flip<.5?-1.0:1.0;
            float leaf=dfBox(q-vec2(0,side*.098*folded),vec2(.118,.098*folded),min(.004,.015*folded));
            vec3 face=side<0.0?vec3(.11,.16,.18):vec3(.076,.119,.145);
            dfPaint(tile,leaf,mix(face,vec3(.040,.069,.09),sin(flip*dfPi)));
            float movingGlyph=dfFlapGlyph(vec2(q.x,q.y/folded),dfFlapCode(flip<.5?previous:target,i))*folded;
            dfPaint(tile,max(leaf,movingGlyph),letter*(side<0.0?1.0:.88)*(.78+.22*folded));
        }
        dfPaint(tile,boxDistance(q,vec2(.128,.004)),vec3(.008,.014,.02));
        for(int sideIndex=0;sideIndex<2;++sideIndex){float x=sideIndex==0?-.126:.126;
            dfPaint(tile,dfBox(q-vec2(x,0),vec2(.008,.021),.004),vec3(.69,.58,.37));
            dfPaint(tile,boxDistance(q-vec2(x,-.005),vec2(.004,.008)),vec3(.91,.80,.55));
        }
        int marks=int(2.0+clamp(density/80.0,0.0,1.0)*5.0);
        for(int k=0;k<7;++k)if(k<marks){float x=-.072+float(k)*.024;
            dfPaint(tile,boxDistance(q-vec2(x,.208),vec2(.006,.002)),vec3(.35,.55,.57),.7);
        }
        ink.rgb=ink.rgb*(1.0-tile.a*tiles)+tile.rgb*tiles;ink.a=tile.a*tiles+ink.a*(1.0-tile.a*tiles);
    }
    if(success>.0001){
        float radius=.292+.006*flow*sin(cycle*3.0);
        float arc=max(abs(length(p)-radius)-.005,-p.y-.21);
        dfPaint(ink,arc,vec3(.17,.53,.49),success*.77);
        float check=min(dfSegment(p,vec2(-.174,-.005),vec2(-.042,.126)),dfSegment(p,vec2(-.042,.126),vec2(.218,-.153)))-.032;
        dfGlow(ink,p,vec2(.27,.20),vec3(.08,.50,.39),success*.26);
        dfPaint(ink,check,vec3(.48,1.0,.70),success);
        dfPaint(ink,max(check,p.y+.017),vec3(.77,1.0,.82),success*.56);
        for(int i=0;i<3;++i)dfPaint(ink,boxDistance(p-vec2((float(i)-1.0)*.044,.342),vec2(.009)),vec3(.52,.90,.71),success);
    }
    return dfStraight(ink);
}

vec4 dfOverprint(vec2 p,float seconds){
    float turn=seconds/24.0,cycle=turn*dfTau;
    float spacing=mix(.60,.29,clamp((density-4.0)/76.0,0.0,1.0));
    float width=clamp((.105+dotRadius*.59)*(1.0+.16*flow),.12,.44);
    vec2 axisA=vec2(.819,.574),axisB=vec2(-.819,.574);
    float bendA=(.025+.055*flow)*sin(dot(p,vec2(-.574,.819))*dfTau*1.2+cycle);
    float bendB=(.023+.047*flow)*sin(dot(p,vec2(.574,.819))*dfTau*1.1-cycle*2.0);
    float bandA=(dot(p,axisA)+bendA)/spacing-turn*2.0;
    float bandB=(dot(p,axisB)+bendB)/spacing+turn*4.0+.23;
    float dA=abs(fract(bandA)-.5)-width,dB=abs(fract(bandB)-.5)-width;
    float a=dfMask(dA),b=dfMask(dB);
    vec3 pigmentA=mod(floor(bandA),2.0)<1.0?vec3(.97,.31,.32):vec3(1.0,.69,.24);
    vec3 pigmentB=mod(floor(bandB),2.0)<1.0?vec3(.13,.70,.90):vec3(.35,.48,.93);
    vec3 overlap=mix(pigmentA*pigmentB*1.6,(pigmentA+pigmentB)*.62,.34+.45*flow);
    float alpha=a+b-a*b;vec3 ink=(pigmentA*a*(1.0-b)+pigmentB*b*(1.0-a)+overlap*a*b)/max(alpha,.000001);
    float edgeA=dfMask(abs(dA+.022)-.006)*a,edgeB=dfMask(abs(dB+.022)-.006)*b;
    ink=mix(ink,vec3(.94,.89,.74),max(edgeA,edgeB)*.38);
    // Open diamond apertures are real transparency, including the moving weave.
    return alpha>.000001?vec4(clamp(ink,0.0,1.0),alpha):vec4(0.0);
}

vec3 dfPetalColour(int index){
    if(index==0)return vec3(.32,.81,.99);if(index==1)return vec3(.52,.46,.98);
    if(index==2)return vec3(1.0,.39,.51);if(index==3)return vec3(1.0,.72,.31);
    if(index==4)return vec3(.44,.91,.61);return vec3(.16,.77,.75);
}
vec4 dfBloom(vec2 p,float seconds){
    vec4 ink=vec4(0);float cycle=seconds/32.0*dfTau;
    vec2 hub=vec2(0,-.045),seed=vec2(0,.393),joint=vec2(0,.235);
    vec3 wire=vec3(.13,.36,.42),pulseColour=vec3(.68,.98,.93);
    float network=dfEase(1.0,6.0,seconds)*(1.0-dfEase(27.0,30.5,seconds));
    dfLine(ink,p,seed,joint,.004,wire,.55+.3*network);
    dfLine(ink,p,joint,hub,.0035,wire,.32+.55*network);
    for(int side=0;side<2;++side){float x=side==0?-.157:.157;vec2 fork=vec2(x,.155);
        dfLine(ink,p,joint,fork,.003,wire,network*.88);
        dfLine(ink,p,fork,hub,.003,wire,network*.78);
        dfPaint(ink,abs(length(p-fork)-.013)-.0027,vec3(.22,.59,.61),network);
    }
    float outward=dfEase(2.0,7.5,seconds),outAlpha=dfEase(1.8,2.5,seconds)*(1.0-dfEase(7.5,8.5,seconds));
    vec2 outbound=mix(seed,hub,outward);
    dfGlow(ink,p-outbound,vec2(.024),vec3(.18,.88,.87),outAlpha*.72);
    dfPaint(ink,dfBox(p-outbound,vec2(.007),.001),pulseColour,outAlpha);
    float reply=dfEase(24.0,29.0,seconds),replyAlpha=dfEase(23.8,24.5,seconds)*(1.0-dfEase(28.5,30.0,seconds));
    vec2 inbound=mix(hub,seed,reply);
    dfGlow(ink,p-inbound,vec2(.024),vec3(.62,.84,.33),replyAlpha*.75);
    dfPaint(ink,dfBox(p-inbound,vec2(.008),.001),vec3(.94,1.0,.66),replyAlpha);
    for(int i=0;i<6;++i){
        float index=float(i),a=-dfPi*.5+index*dfTau/6.0;
        float grow=dfEase(7.0+index*1.35,9.0+index*1.35,seconds)*(1.0-dfEase(23.0+(5.0-index)*.68,25.1+(5.0-index)*.68,seconds));
        float sway=.042*flow*grow*sin(cycle*2.0+index*.8);
        vec2 direction=vec2(cos(a+sway),sin(a+sway)),tangent=vec2(-direction.y,direction.x);
        vec2 node=hub+direction*.085;
        dfLine(ink,p,hub,node,.003,wire,network);
        dfPaint(ink,abs(length(p-node)-.013)-.0026,dfPetalColour(i),network*.9);
        if(grow>.001){
            vec2 q=vec2(dot(p-hub,tangent),dot(p-hub,direction));
            float halfWidth=(.073+.021*flow)*grow;
            float near=.105,far=.115+.282*grow,centre=(near+far)*.5,halfLength=(far-near)*.5;
            float diamond=(abs(q.x)/max(halfWidth,.0001)+abs(q.y-centre)/max(halfLength,.0001)-1.0)*min(halfWidth,halfLength);
            vec3 pigment=dfPetalColour(i);
            dfPaint(ink,diamond,pigment);
            dfPaint(ink,max(diamond,-q.x),pigment*.64);
            dfPaint(ink,max(diamond,abs(q.x)-.0025),mix(pigment,vec3(1),.40),.7);
            dfPaint(ink,max(diamond,abs(q.y-centre)-.002),pigment*.40,.65);
            float opened=dfEase(8.0+index*1.35,9.8+index*1.35,seconds)*(1.0-dfEase(22.0,24.0,seconds));
            dfPaint(ink,length(p-(hub+direction*(far+.022)))-.0055,vec3(.72,.90,.90),opened*.7);
        }
        if(density>22.0+index*9.0){
            vec2 next=hub+vec2(cos(a+dfTau/6.0),sin(a+dfTau/6.0))*.085;
            dfLine(ink,p,node,next,.0019,wire,network*.67);
        }
        float courier=dfEase(7.0+index*1.35,8.2+index*1.35,seconds);
        float courierAlpha=dfEase(6.9+index*1.35,7.2+index*1.35,seconds)*(1.0-dfEase(8.0+index*1.35,8.7+index*1.35,seconds));
        dfPaint(ink,length(p-mix(hub,node,courier))-.0065,pulseColour,courierAlpha);
    }
    dfPaint(ink,dfBox(p-hub,vec2(.021),.004),vec3(.045,.14,.19),network);
    dfPaint(ink,dfBox(p-hub,vec2(.012),.002),vec3(.56,.93,.90),network);
    float breath=.88+.12*cos(cycle);
    dfGlow(ink,p-seed,vec2(.039),vec3(.15,.69,.68),.36+.15*replyAlpha);
    dfPaint(ink,abs(length(p-seed)-.023)-.003,vec3(.19,.62,.64));
    dfPaint(ink,dfBox(rotatePoint(p-seed,dfPi*.25),vec2(.011*breath),.001),vec3(.77,.97,.89));
    return dfStraight(ink);
}

vec4 devfestScene(vec2 metric,vec2 patternUv){
    float shortAxis=min(1.0,1.0/surfaceAspect);
    vec2 p=metric/shortAxis,extent=vec2(1.0,1.0/surfaceAspect)/shortAxis;
    float scale=.72+1.16*dotRadius;
    if(pattern==28)return dfBlocks(p,extent,scale);
    if(pattern==29)return dfToronto(p/scale,mod(mod(phase,40.0)+40.0,40.0));
    if(pattern==30)return dfCompiler(p/scale,mod(mod(phase,24.0)+24.0,24.0));
    if(pattern==31)return dfOverprint(p,mod(mod(phase,24.0)+24.0,24.0));
    if(pattern==32)return dfBloom(p/scale,mod(mod(phase,32.0)+32.0,32.0));
    return vec4(0.0);
}
