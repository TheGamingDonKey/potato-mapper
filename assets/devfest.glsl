// DevFest panel performances. Appended to patterns.frag; no second main.
// Layers accumulate premultiplied coverage. Unpainted projection space remains
// exactly transparent, and the mapper receives straight alpha.
const float dfPi=3.141592653589793,dfTau=6.283185307179586;
const vec3 dfBlue=vec3(66.0,133.0,244.0)/255.0;
const vec3 dfRed=vec3(234.0,67.0,53.0)/255.0;
const vec3 dfYellow=vec3(251.0,188.0,5.0)/255.0;
const vec3 dfGreen=vec3(52.0,168.0,83.0)/255.0;
const vec3 dfPaper=vec3(.91,.945,.99),dfPaleBlue=vec3(.73,.83,.99);
const vec3 dfInk=vec3(.045,.060,.095),dfSurface=vec3(.085,.108,.155);
uniform int dfBoard[140];
uniform int dfActiveType,dfNextType,dfClearRows,dfClearedLines;
uniform vec2 dfActiveCells[4],dfGhostCells[4],dfNextCells[4];
uniform vec4 dfGame; // board, title, row-clear pulse, landing pulse
uniform sampler2D dfTypeAtlas;
uniform float dfTypeRatios[12];

float dfEase(float a,float b,float t){float x=clamp((t-a)/(b-a),0.0,1.0);return x*x*(3.0-2.0*x);}
// Spatial settling can overshoot; opacity always uses the bounded ease above.
float dfSpring(float a,float b,float t){
    float x=clamp((t-a)/(b-a),0.0,1.0);
    return x>=1.0?1.0:(1.0-exp(-7.0*x)*cos(10.0*x))/(1.0-exp(-7.0)*cos(10.0));
}
float dfWindow(float a,float b,float c,float d,float t){return dfEase(a,b,t)*(1.0-dfEase(c,d,t));}
float dfMask(float d){float aa=max(fwidth(d),.00055);return 1.0-smoothstep(-aa,aa,d);}
float dfBox(vec2 p,vec2 halfSize,float radius){return boxDistance(p,halfSize-vec2(radius))-radius;}
float dfSegment(vec2 p,vec2 a,vec2 b){vec2 v=b-a;return length(p-a-v*clamp(dot(p-a,v)/max(dot(v,v),.000001),0.0,1.0));}
float dfEllipse(vec2 p,vec2 r){return (length(p/r)-1.0)*min(r.x,r.y);}
float dfTriangle(vec2 p,vec2 a,vec2 b,vec2 c){
    vec2 ab=b-a,bc=c-b,ca=a-c;float side=sign(ab.x*(c.y-a.y)-ab.y*(c.x-a.x));
    return max(max(dot(p-a,normalize(vec2(ab.y,-ab.x)))*side,dot(p-b,normalize(vec2(bc.y,-bc.x)))*side),dot(p-c,normalize(vec2(ca.y,-ca.x)))*side);
}
float dfAngleDelta(float a,float b){return atan(sin(a-b),cos(a-b));}
vec3 dfGoogle(int index){int i=(index%4+4)%4;if(i==0)return dfBlue;if(i==1)return dfRed;if(i==2)return dfYellow;return dfGreen;}
void dfPaint(inout vec4 ink,float d,vec3 pigment,float opacity){
    float a=dfMask(d)*clamp(opacity,0.0,1.0);ink.rgb=ink.rgb*(1.0-a)+pigment*a;ink.a=a+ink.a*(1.0-a);
}
void dfPaint(inout vec4 ink,float d,vec3 pigment){dfPaint(ink,d,pigment,1.0);}
void dfLine(inout vec4 ink,vec2 p,vec2 a,vec2 b,float width,vec3 pigment,float alpha){dfPaint(ink,dfSegment(p,a,b)-width,pigment,alpha);}
void dfLayer(inout vec4 ink,vec4 layer,float alpha){
    float a=layer.a*clamp(alpha,0.0,1.0);ink.rgb=ink.rgb*(1.0-a)+layer.rgb*clamp(alpha,0.0,1.0);ink.a=a+ink.a*(1.0-a);
}
vec4 dfStraight(vec4 ink){return ink.a>.000001?vec4(clamp(ink.rgb/ink.a,0.0,1.0),clamp(ink.a,0.0,1.0)):vec4(0.0);}

// Cached Google Sans: 1024 x 768, twelve 64px rows. Text has no opaque card
// baked into it. Explicit row clipping prevents neighbouring labels leaking.
void dfText(inout vec4 ink,vec2 p,vec2 centre,float height,int row,vec3 pigment,float opacity){
    if(height<.0001||opacity<.0001||dfTypeRatios[row]<.001)return;
    vec2 q=(p-centre)/height;
    if(abs(q.y)>.499||abs(q.x)>min(7.99,dfTypeRatios[row]*.5+.08))return;
    vec2 uv=vec2(.5+q.x/16.0,(float(row)+.5+q.y)/12.0);
    float a=texture(dfTypeAtlas,uv).r*clamp(opacity,0.0,1.0);
    ink.rgb=ink.rgb*(1.0-a)+pigment*a;ink.a=a+ink.a*(1.0-a);
}
void dfTextFit(inout vec4 ink,vec2 p,vec2 centre,float height,float maxWidth,int row,vec3 pigment,float opacity){
    dfText(ink,p,centre,min(height,maxWidth/max(dfTypeRatios[row],.01)),row,pigment,opacity);
}
float dfCookie(vec2 p,float radius,float lobes,float softness){
    float a=atan(p.y,p.x);return length(p)-radius*(1.0+softness*cos(a*lobes));
}
void dfSpark(inout vec4 ink,vec2 p,float radius,vec3 pigment,float alpha){
    float d=min(dfBox(p,vec2(radius,.0028),.0027),dfBox(p,vec2(.0028,radius),.0027));
    dfPaint(ink,d,pigment,alpha);
}

vec3 dfBlockColour(int kind){
    if(kind==1)return dfBlue;if(kind==2)return dfYellow;if(kind==3)return dfPaleBlue;
    if(kind==4)return dfGreen;if(kind==5)return dfRed;if(kind==6)return mix(dfBlue,dfInk,.20);
    return mix(dfRed,dfPaper,.30);
}
void dfBrick(inout vec4 ink,vec2 p,int kind,float strength){
    // One continuous rounded face, with no bevel, inset, or simulated LED.
    dfPaint(ink,dfBox(p,vec2(.452),.125),dfBlockColour(kind)*strength);
}
float dfLineNumeral(vec2 p,int value){
    // The replay clears zero, four, then eight lines. These are smooth drawn
    // numerals rather than the former seven-segment display.
    if(value>=8)return min(abs(dfEllipse(p-vec2(0,-.020),vec2(.022,.020))),abs(dfEllipse(p-vec2(0,.018),vec2(.025,.023))))-.0058;
    if(value>=4)return min(min(dfSegment(p,vec2(.015,-.040),vec2(.015,.040)),dfSegment(p,vec2(.007,-.040),vec2(-.026,.012))),dfSegment(p,vec2(-.026,.012),vec2(.028,.012)))-.0060;
    return abs(dfEllipse(p,vec2(.025,.038)))-.0060;
}
vec4 dfBlocks(vec2 p,vec2 extent,float scale){
    vec4 ink=vec4(0);vec2 q=p/scale;
    float seconds=mod(mod(phase,48.0)+48.0,48.0),cycle=seconds/48.0*dfTau;
    float detail=clamp((density-4.0)/76.0,0.0,1.0);
    if(dfGame.x>.0001&&abs(q.x)<.43&&abs(q.y)<.49){
        vec4 game=vec4(0);float frame=dfBox(q,vec2(.393,.451),.051);
        dfPaint(game,frame,dfSurface);
        dfPaint(game,abs(frame)-.0016,dfPaleBlue,.22);
        // Four orbiting colour strokes answer the actual landing/clear state.
        float angle=atan(q.y/.451,q.x/.393);
        for(int i=0;i<4;++i){
            float orbit=cycle*6.0+float(i)*dfPi*.5;
            float span=.24+.17*flow+.30*dfGame.z;
            float rim=max(abs(frame)-(.0025+.0020*dfGame.w+.0030*dfGame.z),abs(dfAngleDelta(angle,orbit))-span);
            dfPaint(game,rim,dfGoogle(i),.74+.26*max(dfGame.z,dfGame.w));
        }
        dfTextFit(game,q,vec2(-.055,-.388),.051,.47,10,dfPaper,1.0);
        for(int i=0;i<4;++i){
            vec2 dot=vec2(.243+float(i)*.025,-.388);
            float r=.0065+.0035*dfGame.w*(1.0-float(i)*.16);
            dfPaint(game,length(q-dot)-r,dfGoogle(i));
        }
        vec2 boardCentre=vec2(-.065,.034);
        dfPaint(game,dfBox(q-boardCentre,vec2(.260,.360),.025),vec3(.025,.037,.064));
        dfPaint(game,abs(dfBox(q-boardCentre,vec2(.260,.360),.025))-.0013,dfBlue,.22+.32*dfGame.z);
        // Board coordinates and gameplay uniforms are unchanged.
        vec2 well=(q-vec2(-.315,-.316))/.05;
        if(all(greaterThanEqual(well,vec2(0)))&&all(lessThan(well,vec2(10,14)))){
            ivec2 cell=ivec2(floor(well));vec2 local=fract(well)-.5;
            dfPaint(game,length(local)-(.024+.012*detail),dfPaleBlue,.09+.25*detail);
            int block=dfBoard[cell.y*10+cell.x];
            if(dfActiveType>0)for(int i=0;i<4;++i){
                vec2 ghost=well-dfGhostCells[i]-.5;
                dfPaint(game,abs(dfBox(ghost,vec2(.437),.12))-.022,dfBlockColour(dfActiveType),.15+.24*detail);
            }
            if(block>0)dfBrick(game,local,block,.93);
            if(dfActiveType>0)for(int i=0;i<4;++i)dfBrick(game,well-dfActiveCells[i]-.5,dfActiveType,1.0);
            if((dfClearRows&(1<<cell.y))!=0){
                float sweep=.70+.30*cos(well.x*.35-dfGame.z*dfPi);
                dfPaint(game,dfBox(local,vec2(.46),.12),dfPaper,dfGame.z*sweep*(.68+.27*flow));
            }
            dfPaint(game,abs(well.y-13.94)-.045,dfBlue,dfGame.w*(.50+.40*flow));
        }
        // Separate compact next-piece and line-count pills keep the board first.
        vec2 nextCentre=vec2(.285,-.201);
        dfPaint(game,dfBox(q-nextCentre,vec2(.073,.111),.032),mix(dfBlue,dfInk,.73));
        dfTextFit(game,q,vec2(.285,-.273),.038,.116,4,dfPaleBlue,1.0);
        if(dfNextType>0){
            vec2 low=vec2(5),high=vec2(0);
            for(int i=0;i<4;++i){low=min(low,dfNextCells[i]);high=max(high,dfNextCells[i]);}
            vec2 next=(q-vec2(.285,-.185))/.029+(low+high)*.5;
            for(int i=0;i<4;++i)dfBrick(game,next-dfNextCells[i],dfNextType,1.0);
        }
        dfPaint(game,dfBox(q-vec2(.285,.003),vec2(.073,.077),.035),dfPaleBlue);
        dfTextFit(game,q,vec2(.285,-.041),.031,.113,5,dfInk,.88);
        vec2 count=(q-vec2(.285,.018))/(.78+.07*dfGame.z);
        dfPaint(game,dfLineNumeral(count,dfClearedLines),dfInk);
        // The lower side tile softly reshapes on lock; it is an event emblem.
        vec2 emblem=q-vec2(.285,.206);
        float roll=.09*flow*sin(cycle*8.0)+.18*dfGame.w;
        dfPaint(game,dfCookie(rotatePoint(emblem,roll),.058+.006*dfGame.z,4.0,.10),dfGreen);
        dfText(game,q,vec2(.285,.204),.058,11,dfPaper,1.0);
        dfTextFit(game,q,vec2(-.03,.419),.030,.60,3,dfPaleBlue,.82);
        dfLayer(ink,game,dfGame.x);
    }
    if(dfGame.y>.0001){
        float event=dfGame.y,arrival=dfSpring(39.2,40.8,seconds);
        bool second=dfTypeRatios[1]>.001;
        float firstY=second?-.107:0.0;
        dfTextFit(ink,p,vec2(0,firstY+.035*(1.0-arrival)),.235,.87*extent.x,0,dfPaper,event);
        if(second)dfTextFit(ink,p,vec2(0,.126-.026*(1.0-arrival)),.196,.73*extent.x,1,dfYellow,event);
        for(int i=0;i<4;++i){
            float fi=float(i),a=cycle*2.0+fi*dfPi*.5;
            vec2 centre=vec2((fi-1.5)*.067,-.321-.009*flow*sin(a));
            vec2 local=rotatePoint(p-centre,.16*sin(a));
            float rounding=.008+.007*(.5+.5*sin(a));
            dfPaint(ink,dfBox(local,vec2(.018),rounding),dfGoogle(i),event);
        }
        dfTextFit(ink,p,vec2(0,.313),.046,.76*extent.x,9,dfPaleBlue,event*.87);
        for(int i=0;i<8;++i)if(float(i)<2.0+6.0*detail){
            float fi=float(i),side=mod(fi,2.0)<.5?-1.0:1.0;
            vec2 centre=vec2(side*(.32+.024*sin(fi+cycle*4.0)),(floor(fi*.5)-1.5)*.15);
            dfSpark(ink,rotatePoint(p-centre,cycle*2.0+fi),.010+.004*flow,dfGoogle(i),event*.72);
        }
    }
    return dfStraight(ink);
}

float dfSeed(vec2 p){return fract(sin(dot(p,vec2(17.37,63.71)))*4378.353);}
void dfBuilding(inout vec4 ink,vec2 p,vec2 centre,vec2 halfSize,int index,float cycle,float signal,float alpha){
    // These group opacities depend only on the animation clock/uniforms.
    // Skip invisible geometry before evaluating its distance fields; keeping
    // the branch uniform also preserves dfMask's derivative antialiasing.
    if(alpha<=0.0)return;
    vec2 q=p-centre;float radius=min(.018,min(halfSize.x,halfSize.y)*.45);
    float face=dfBox(q,halfSize,radius);
    vec3 colour=dfGoogle(index);
    if(index==2||index==5)colour=mix(colour,dfPaper,.58);
    else colour=mix(colour,dfInk,.27);
    dfPaint(ink,face,colour,alpha);
    float crown=max(face,abs(q.y+halfSize.y-.014)-.012);
    dfPaint(ink,crown,mix(dfGoogle(index),dfPaper,.20),alpha);
    float amount=clamp((density-4.0)/76.0,0.0,1.0);
    vec2 grid=(q+halfSize-vec2(.009,.039))/vec2(.023,.032);
    vec2 local=fract(grid)-.5,cell=floor(grid);
    if(abs(q.x)<halfSize.x-.010&&q.y>-halfSize.y+.040&&q.y<halfSize.y-.013){
        float seed=dfSeed(cell+float(index)*4.17);
        float lit=1.0-smoothstep(.21+.59*amount,.26+.59*amount,seed);
        float wave=.64+.36*sin(cycle*4.0+q.y*17.0+float(index)*.7);
        vec3 window=mix(dfPaleBlue,dfYellow,signal*wave);
        dfPaint(ink,dfBox(local,vec2(.22,.18),.12),window,alpha*lit*(.35+.34*wave+.27*signal));
    }
}
void dfCloud(inout vec4 ink,vec2 p,vec2 centre,float size,float morph,float alpha){
    if(alpha<=0.0)return;
    vec2 q=(p-centre)/size;
    float cloud=dfBox(q-vec2(0,.12),vec2(.78,.24),.23);
    cloud=min(cloud,length(q-vec2(-.31,0))-(.33+.05*morph));
    cloud=min(cloud,length(q-vec2(.15,-.13))-(.43-.05*morph));
    dfPaint(ink,cloud*size,dfPaleBlue,alpha);
}
void dfTrain(inout vec4 ink,vec2 p,float x,float cycle,float alpha){
    if(alpha<=0.0)return;
    for(int i=0;i<3;++i){
        float fi=float(i);vec2 q=p-vec2(x-fi*.087,.278+.0025*flow*sin(cycle*12.0-fi));
        dfPaint(ink,dfBox(q,vec2(.041,.021),.011),i==0?dfRed:mix(dfRed,dfPaper,.22),alpha);
        dfPaint(ink,dfBox(q-vec2(0,-.005),vec2(.034,.009),.006),dfPaper,alpha);
        for(int j=0;j<3;++j)dfPaint(ink,dfBox(q-vec2(-.022+float(j)*.022,-.005),vec2(.007,.005),.002),dfInk,alpha);
        dfPaint(ink,length(q-vec2(-.024,.021))-.005,dfPaleBlue,alpha);
        dfPaint(ink,length(q-vec2(.024,.021))-.005,dfPaleBlue,alpha);
    }
}
vec4 dfToronto(vec2 p,float seconds){
    vec4 ink=vec4(0);float cycle=seconds/40.0*dfTau;
    float city=dfWindow(.15,1.3,33.4,37.2,seconds);
    float transform=dfWindow(21.0,25.0,31.6,35.8,seconds);
    float title=dfWindow(24.0,25.5,31.7,33.6,seconds);
    float detail=clamp((density-4.0)/76.0,0.0,1.0);
    float signal=dfWindow(8.0,11.0,18.8,21.0,seconds);
    float skyline=city*(1.0-.12*transform);
    // Three cloud groups travel at different speeds and gently change contour.
    for(int i=0;i<3;++i){
        float fi=float(i),travel=fract(seconds/40.0*(i==1?2.0:1.0)+fi*.31);
        float fade=dfEase(0.0,.14,travel)*(1.0-dfEase(.83,1.0,travel));
        vec2 centre=vec2(-.52+travel*1.04,-.357+fi*.062+.009*flow*sin(cycle*2.0+fi));
        dfCloud(ink,p,centre,.056+fi*.009,sin(cycle*2.0+fi),city*(1.0-transform)*fade*.76);
    }
    const float xs[8]=float[8](-.392,-.300,-.217,.025,.105,.205,.300,.392);
    const float widths[8]=float[8](.043,.039,.031,.042,.037,.043,.039,.032);
    const float heights[8]=float[8](.104,.184,.125,.145,.252,.204,.146,.101);
    // Buildings rise in a staggered spatial spring. Later the same pieces
    // become two rows of title punctuation, instead of fading a static skyline.
    for(int i=0;i<8;++i){
        float fi=float(i),grow=dfSpring(.25+fi*.26,1.9+fi*.26,seconds);
        float departure=1.0-dfEase(34.0+fi*.12,36.5+fi*.12,seconds);
        float h=heights[i]*max(.02,grow)*departure;
        float nod=(.002+.006*flow)*sin(cycle*4.0+fi*.65)*dfEase(3.0,5.0,seconds);
        vec2 centre=vec2(xs[i],.251-h+nod);
        vec2 titleSlot=vec2((mod(fi,4.0)-1.5)*.191,i<4?-.207:.218);
        float piece=dfSpring(21.0+fi*.10,23.8+fi*.10,seconds)*(1.0-dfEase(31.8,35.8,seconds));
        centre=mix(centre,titleSlot,piece);
        vec2 halfSize=mix(vec2(widths[i]*(1.0+.22*(1.0-grow)),max(.004,h)),vec2(.066,.020+.005*sin(fi+cycle*4.0)),clamp(piece,0.0,1.0));
        dfBuilding(ink,p,centre,halfSize,i,cycle,signal,skyline);
    }
    // All waterfront objects share a clock-only visibility envelope. During
    // the title hold none can contribute, including their antialiased edges.
    float shore=city*(1.0-transform);
    if(shore>0.0){
    // The CN Tower assembles from its stem, deck and antenna independently.
    float towerGrow=dfSpring(.8,3.4,seconds),towerAlpha=city*(1.0-transform);
    vec2 towerP=vec2(p.x,(p.y-.255)/max(.08,towerGrow)+.255);
    vec2 deck=vec2(-.115,-.222);
    dfPaint(ink,dfTriangle(towerP,vec2(-.139,.255),vec2(-.091,.255),vec2(-.115,-.238)),dfPaper,towerAlpha);
    dfPaint(ink,dfTriangle(towerP,vec2(-.123,.255),vec2(-.104,.255),vec2(-.113,-.219)),dfPaleBlue,towerAlpha);
    float deckBounce=.006*flow*sin(cycle*4.0)*signal;
    vec2 deckP=towerP-deck-vec2(0,deckBounce);
    dfPaint(ink,dfEllipse(deckP,vec2(.061,.021)),dfBlue,towerAlpha);
    dfPaint(ink,dfBox(deckP-vec2(0,-.002),vec2(.052,.007),.006),dfPaleBlue,towerAlpha);
    dfPaint(ink,dfEllipse(towerP-vec2(-.115,-.248),vec2(.030,.007)),dfPaper,towerAlpha);
    dfLine(ink,towerP,vec2(-.115,-.252),vec2(-.115,-.419),.0033,dfPaper,towerAlpha);
    dfPaint(ink,dfBox(towerP-vec2(-.115,-.298),vec2(.011,.008),.006),dfBlue,towerAlpha);
    dfPaint(ink,length(towerP-vec2(-.115,-.427))-(.004+.002*signal),dfRed,towerAlpha);
    // A coloured elevator climbs the mast; the observation deck answers it.
    float climb=fract((seconds-7.0)/8.0);
    float elevator=dfWindow(7.0,8.0,20.0,21.0,seconds)*dfEase(0.0,.06,climb)*(1.0-dfEase(.91,1.0,climb));
    if(elevator>0.0){
        vec2 lift=vec2(-.115,mix(.20,-.222,dfEase(.05,.90,climb)));
        dfPaint(ink,dfBox(towerP-lift,vec2(.007,.015),.006),dfYellow,elevator*towerAlpha);
    }
    if(signal>0.0)dfPaint(ink,abs(dfEllipse(deckP,vec2(.068+.009*signal,.027)))-.002,dfGreen,towerAlpha*signal);
    float dome=max(dfEllipse(p-vec2(-.238,.252),vec2(.073,.035)),p.y-.252);
    dfPaint(ink,dome,mix(dfBlue,dfPaper,.50),city*(1.0-transform));
    dfPaint(ink,max(abs(dfEllipse(p-vec2(-.238,.252),vec2(.052,.026)))-.002,p.y-.252),dfPaper,city*(1.0-transform)*.7);
    dfLine(ink,p,vec2(-.445,.266),vec2(.445,.266),.004,dfBlue,shore);
    dfLine(ink,p,vec2(-.445,.304),vec2(.445,.304),.002,dfPaleBlue,shore*.55);
    float trainTravel=fract(seconds/10.0+.16);
    float trainAlpha=dfEase(0.0,.12,trainTravel)*(1.0-dfEase(.88,1.0,trainTravel));
    dfTrain(ink,p,mix(-.58,.69,trainTravel),cycle,shore*trainAlpha);
    // Discrete water ribbons, a ferry and a sailboat leave the lake open black.
    for(int i=0;i<7;++i)if(float(i)<3.0+4.0*detail){
        float fi=float(i),wave=(.002+.0035*flow)*sin(p.x*22.0-cycle*4.0+fi*1.2);
        float span=.425-fi*.024,centre=.016*sin(cycle*2.0+fi);
        float water=max(abs(p.y-(.328+fi*.017)-wave)-.0018,abs(p.x-centre)-span);
        dfPaint(ink,water,mix(dfBlue,dfGreen,.12+fi*.045),shore*(.54-fi*.045));
        float glint=max(abs(p.y-(.328+fi*.017)-wave)-.0024,abs(p.x+.115-.012*sin(cycle*2.0+fi))-(.014+fi*.004));
        dfPaint(ink,glint,dfPaleBlue,shore*.64);
    }
    for(int i=0;i<2;++i){
        float fi=float(i),travel=fract(seconds/(i==0?20.0:40.0)+.23+fi*.41);
        float boatAlpha=dfEase(.02,.14,travel)*(1.0-dfEase(.85,.99,travel))*shore;
        if(boatAlpha<=0.0)continue;
        float x=mix(-.48,.48,travel)*(i==0?1.0:-1.0);
        vec2 q=rotatePoint(p-vec2(x,.351+fi*.049+.004*flow*sin(cycle*8.0+fi)),.025*flow*sin(cycle*8.0+fi));
        float hull=max(dfEllipse(q,vec2(.039,.014)),-q.y);
        dfPaint(ink,hull,i==0?dfYellow:dfPaper,boatAlpha);
        if(i==0){
            dfLine(ink,q,vec2(0,0),vec2(0,-.049),.0018,dfPaper,boatAlpha);
            dfPaint(ink,dfTriangle(q,vec2(-.003,-.046),vec2(-.003,-.006),vec2(-.029,-.006)),dfPaper,boatAlpha);
            dfPaint(ink,dfTriangle(q,vec2(.004,-.035),vec2(.004,-.006),vec2(.026,-.006)),dfRed,boatAlpha);
        }else{
            dfPaint(ink,dfBox(q-vec2(0,-.010),vec2(.023,.009),.004),dfBlue,boatAlpha);
            dfPaint(ink,dfBox(q-vec2(0,-.010),vec2(.016,.003),.002),dfPaleBlue,boatAlpha);
        }
        dfLine(ink,q,vec2(-.047,.016),vec2(-.077-.012*flow,.016),.0016,dfPaleBlue,boatAlpha*.58);
    }
    }
    // The assembled city resolves into a large, clean event lockup.
    if(title>0.0){
    float titleSettle=dfSpring(23.5,25.6,seconds);
    dfTextFit(ink,p,vec2(0,-.035+.022*(1.0-titleSettle)),.161,.83,10,dfPaper,title);
    dfTextFit(ink,p,vec2(0,.095),.082,.55,2,dfPaleBlue,title);
    dfTextFit(ink,p,vec2(0,.338),.044,.75,3,dfPaleBlue,title*.9);
    }
    // Four seed pills remain at the loop seam, ready to become the next city.
    float seedAlpha=1.0-.70*city;
    for(int i=0;i<4;++i){
        float fi=float(i),breath=.002*flow*sin(cycle*4.0+fi*dfPi*.5);
        vec2 q=p-vec2((fi-1.5)*.049,.419+breath);
        dfPaint(ink,dfBox(q,vec2(.016,.006+.002*transform),.0055),dfGoogle(i),seedAlpha);
    }
    return dfStraight(ink);
}

float dfCheck(vec2 p,float width){return min(dfSegment(p,vec2(-.075,-.002),vec2(-.020,.053)),dfSegment(p,vec2(-.020,.053),vec2(.088,-.066)))-width;}
void dfCodeIcon(inout vec4 ink,vec2 q,float cycle,float emphasis,float alpha){
    dfText(ink,q,vec2(0,-.051),.119,11,dfPaper,alpha);
    int rows=int(2.0+clamp((density-4.0)/76.0,0.0,1.0)*3.0);
    for(int j=0;j<5;++j)if(j<rows){
        float fj=float(j),shift=.009*flow*sin(cycle*4.0-fj*.6);
        float halfWidth=.033+.009*mod(fj,3.0);
        dfPaint(ink,dfBox(q-vec2(-.015+shift,.015+fj*.018),vec2(halfWidth,.004),.0038),j==1?dfYellow:dfPaleBlue,alpha*(.55+.35*emphasis));
    }
}
void dfBuildIcon(inout vec4 ink,vec2 q,float cycle,float emphasis,float alpha){
    float angle=.09*flow*sin(cycle*4.0)+emphasis*.20;
    for(int j=0;j<4;++j){
        float fj=float(j),a=fj*dfPi*.5+angle;
        vec2 centre=vec2(cos(a),sin(a))*(.042+.009*emphasis);
        vec2 local=rotatePoint(q-centre,a+dfPi*.25);
        float roundness=.009+.009*(.5+.5*sin(cycle*4.0+fj));
        dfPaint(ink,dfBox(local,vec2(.030),roundness),dfGoogle(j),alpha);
    }
    dfPaint(ink,length(q)-.013,dfPaper,alpha);
}
void dfShipIcon(inout vec4 ink,vec2 q,float cycle,float emphasis,float alpha){
    q.y+=(.005+.012*flow)*sin(cycle*4.0)*emphasis;
    dfPaint(ink,dfBox(q-vec2(0,.043),vec2(.061,.012),.009),dfPaleBlue,alpha);
    dfLine(ink,q,vec2(0,.033),vec2(0,-.063),.010,dfPaper,alpha);
    dfLine(ink,q,vec2(-.035,-.028),vec2(0,-.063),.010,dfPaper,alpha);
    dfLine(ink,q,vec2(.035,-.028),vec2(0,-.063),.010,dfPaper,alpha);
}
vec4 dfCompiler(vec2 p,float seconds){
    vec4 ink=vec4(0);float cycle=seconds/24.0*dfTau;
    float success=dfWindow(16.2,17.7,20.5,22.3,seconds);
    float merge=dfWindow(15.6,17.4,21.0,23.6,seconds);
    float code=1.0-dfEase(4.5,6.0,seconds)+dfEase(22.0,24.0,seconds);
    float build=dfWindow(4.5,6.0,10.4,11.9,seconds);
    float ship=dfWindow(10.4,11.9,16.1,17.4,seconds);
    dfTextFit(ink,p,vec2(0,-.319),.056,.78,3,dfPaleBlue,1.0-.65*success);
    // Packets connect the semantic stages; card surfaces react in sequence.
    if(merge<1.0){
    for(int i=0;i<2;++i){
        float fi=float(i),travel=fract(seconds/6.0-fi*.27);
        vec2 a=vec2(-.258+fi*.30,.027),b=vec2(-.042+fi*.30,.027);
        dfLine(ink,p,a,b,.003,dfBlue,(1.0-merge)*.55);
        vec2 centre=mix(a,b,dfEase(.05,.95,travel));
        float visible=dfEase(0.0,.09,travel)*(1.0-dfEase(.91,1.0,travel));
        dfPaint(ink,dfBox(p-centre,vec2(.012,.006),.005),i==0?dfYellow:dfGreen,visible*(1.0-merge));
    }
    for(int i=0;i<3;++i){
        float fi=float(i),emphasis=i==0?clamp(code,0.0,1.0):(i==1?build:ship);
        float breathing=(.003+.011*flow)*sin(cycle*4.0-fi*.80);
        vec2 centre=vec2((fi-1.0)*.296*(1.0-merge),breathing-.023*emphasis+.11*merge);
        float size=1.0+.055*emphasis-.48*merge;
        vec2 q=rotatePoint((p-centre)/max(size,.1),.035*flow*sin(cycle*4.0-fi)*(1.0-merge));
        vec4 card=vec4(0);
        vec3 surface=i==0?mix(dfBlue,dfInk,.40):(i==1?vec3(.12,.22,.17):vec3(.21,.16,.095));
        float radius=.032+.025*emphasis+.018*flow*(.5+.5*sin(cycle*2.0+fi));
        dfPaint(card,dfBox(q,vec2(.133,.201),radius),surface);
        dfPaint(card,abs(dfBox(q,vec2(.133,.201),radius))-.0018,dfGoogle(i==2?2:i*3),.25+.50*emphasis);
        dfTextFit(card,q,vec2(0,.137),.052,.225,6+i,dfPaper,.75+.25*emphasis);
        if(i==0)dfCodeIcon(card,q,cycle,emphasis,1.0);
        else if(i==1)dfBuildIcon(card,q-vec2(0,-.031),cycle,emphasis,1.0);
        else dfShipIcon(card,q-vec2(0,-.025),cycle,emphasis,1.0);
        dfPaint(card,dfBox(q-vec2(0,.177),vec2(.032+.048*emphasis,.003),.0028),dfGoogle(i==2?2:i*3),.8);
        dfLayer(ink,card,1.0-merge);
    }
    }
    if(success>.0001){
        float arrive=dfSpring(16.3,18.0,seconds);
        float size=.88+.12*arrive;
        vec2 q=rotatePoint((p-vec2(0,-.051))/size,.13*(1.0-arrive));
        float radius=.072+.047*dfEase(17.6,19.2,seconds);
        dfPaint(ink,dfBox(q,vec2(.149),radius),dfGreen,success);
        dfPaint(ink,dfCheck(q,.016),dfPaper,success);
        dfTextFit(ink,p,vec2(0,.207),.105,.80,10,dfPaper,success);
        for(int i=0;i<8;++i)if(float(i)<3.0+5.0*clamp(density/80.0,0.0,1.0)){
            float fi=float(i),a=fi*dfTau/8.0+.07*flow*sin(cycle*4.0);
            float reach=.239+.022*flow*sin(cycle*4.0+fi);
            vec2 centre=vec2(cos(a),sin(a))*reach+vec2(0,-.051);
            vec2 local=rotatePoint(p-centre,a+cycle*2.0);
            dfPaint(ink,dfBox(local,vec2(.011,.023),.010),dfGoogle(i),success*.93);
        }
    }
    dfTextFit(ink,p,vec2(0,.358),.035,.77,9,dfPaleBlue,.72);
    return dfStraight(ink);
}

vec4 dfOverprint(vec2 p,float seconds){
    float turn=seconds/24.0,cycle=turn*dfTau;
    float detail=clamp((density-4.0)/76.0,0.0,1.0);
    float spacing=mix(.64,.31,detail);
    float width=clamp(.14+dotRadius*.33+.025*flow,.16,.28);
    float swivel=.095*flow*sin(cycle*2.0);
    vec2 axisA=vec2(cos(.56+swivel),sin(.56+swivel));
    vec2 axisB=vec2(cos(2.58-swivel),sin(2.58-swivel));
    float alongA=dot(p,vec2(-axisA.y,axisA.x)),alongB=dot(p,vec2(-axisB.y,axisB.x));
    float bendA=(.019+.058*flow)*sin(alongA*dfTau*1.5+cycle*2.0);
    float bendB=(.023+.049*flow)*sin(alongB*dfTau*1.3-cycle*2.0);
    float bandA=(dot(p,axisA)+bendA)/spacing-turn*2.0;
    float bandB=(dot(p,axisB)+bendB)/spacing+turn*4.0+.23;
    float swellA=.026*sin(alongA*9.0-cycle*4.0),swellB=.026*sin(alongB*9.0+cycle*4.0);
    float dA=(abs(fract(bandA)-.5)-width-swellA)*spacing;
    float dB=(abs(fract(bandB)-.5)-width-swellB)*spacing;
    float a=dfMask(dA),b=dfMask(dB);
    vec3 pigmentA=mod(floor(bandA),2.0)<1.0?dfBlue:dfGreen;
    vec3 pigmentB=mod(floor(bandB),2.0)<1.0?dfRed:dfYellow;
    // Each aperture eases from a rounded diamond to a circular opening.
    vec2 lattice=vec2(fract(bandA)-.5,fract(bandB)-.5);
    float shape=.5+.5*sin(cycle*2.0);
    float hole=mix((abs(lattice.x)+abs(lattice.y))*.7071,length(lattice),shape)-(.093+.030*flow);
    float aperture=dfMask(hole*spacing);
    a*=1.0-aperture;b*=1.0-aperture;
    float alpha=a+b-a*b;
    vec3 overlap=mix(pigmentA,pigmentB,.48)*.82;
    vec4 ink=vec4(pigmentA*a*(1.0-b)+pigmentB*b*(1.0-a)+overlap*a*b,alpha);
    // Ribbons open an actual transparent space, then become a frame for type.
    float event=dfWindow(9.0,12.0,18.0,21.0,seconds);
    float title=dfWindow(11.0,12.3,18.0,19.6,seconds);
    vec2 opening=vec2(.43,.164)*event;
    if(event>.001){
        float cut=dfMask(dfBox(p,opening,max(.001,.066*event)));
        ink*=1.0-cut;
    }
    if(title>0.0){
        float arrival=dfSpring(10.9,12.5,seconds);
        dfTextFit(ink,p,vec2(0,-.025+.023*(1.0-arrival)),.142,.79,10,dfPaper,title);
        dfTextFit(ink,p,vec2(0,.087),.040,.76,3,dfPaleBlue,title);
        for(int i=0;i<4;++i){
            float fi=float(i),side=i<2?-1.0:1.0;
            vec2 centre=vec2((mod(fi,2.0)-.5)*.145,side*(.213+.008*flow*sin(cycle*4.0+fi)));
            vec2 q=rotatePoint(p-centre,.16*sin(cycle*4.0+fi));
            dfPaint(ink,dfBox(q,vec2(.022,.009+.004*event),.008),dfGoogle(i),title);
        }
    }
    return dfStraight(ink);
}

vec4 dfBloom(vec2 p,float seconds){
    vec4 ink=vec4(0);float cycle=seconds/32.0*dfTau;
    float detail=clamp((density-4.0)/76.0,0.0,1.0);
    float network=dfWindow(1.0,4.0,27.0,30.5,seconds);
    float event=dfWindow(17.0,20.5,24.8,28.0,seconds);
    float title=dfWindow(19.3,20.8,24.4,26.1,seconds);
    vec2 hub=vec2(0,-.040),seed=vec2(0,.373),joint=vec2(0,.241);
    vec3 wire=mix(dfBlue,dfPaleBlue,.12);
    dfLine(ink,p,seed,joint,.0034,wire,.48+.30*network);
    if(network>0.0&&event<1.0){
    dfLine(ink,p,joint,hub,.0028,wire,network*(1.0-event)*.66);
    for(int side=0;side<2;++side){
        vec2 fork=vec2(side==0?-.139:.139,.178);
        dfLine(ink,p,joint,fork,.0023,dfGreen,network*(1.0-event)*.65);
        dfLine(ink,p,fork,hub,.0023,dfBlue,network*(1.0-event)*.45);
        dfPaint(ink,length(p-fork)-.007,dfPaleBlue,network*(1.0-event));
    }
    }
    float packet=dfWindow(1.3,1.8,4.7,5.5,seconds)+dfWindow(26.6,27.2,30.2,31.0,seconds);
    if(packet>0.0){
        float outbound=dfEase(1.5,4.9,seconds),returning=dfEase(27.0,30.5,seconds);
        vec2 courier=mix(seed,hub,outbound);
        if(seconds>24.0)courier=mix(hub,seed,returning);
        dfPaint(ink,dfBox(p-courier,vec2(.009,.014),.008),dfYellow,packet);
    }
    // Six broad, soft petals unfold in sequence, then re-form as a title wreath.
    // Pulse and inter-petal windows are entirely inside network's active span.
    if(network>0.0){
    for(int i=0;i<6;++i){
        float fi=float(i),a=-dfPi*.5+fi*dfTau/6.0;
        float open=dfSpring(4.2+fi*.65,6.8+fi*.65,seconds);
        float fold=1.0-dfEase(26.0+(5.0-fi)*.38,28.1+(5.0-fi)*.38,seconds);
        float grow=open*fold;
        float sway=(.024+.044*flow)*sin(cycle*4.0+fi*.65)*grow;
        vec2 direction=vec2(cos(a+sway),sin(a+sway));
        vec2 node=hub+direction*.088;
        if(event<1.0)dfLine(ink,p,hub,node,.0025,wire,network*(1.0-event)*.8);
        if(grow>.0001){
            vec2 centre=hub+direction*(.071+.122*grow);
            vec2 wreath=vec2(cos(a),sin(a))*vec2(.354,.240)+vec2(0,-.018);
            centre=mix(centre,wreath,event);
            float rotation=dfPi*.5-a-sway+.65*(1.0-min(grow,1.0))+event*.32*sin(fi);
            vec2 q=rotatePoint(p-centre,rotation);
            float halfWidth=(.061+.009*flow*sin(cycle*4.0+fi))*max(.10,grow);
            float halfLength=(.043+.099*grow)*(1.0-.56*event);
            halfWidth*=1.0-.38*event;
            float radius=min(halfWidth,halfLength)*(.73+.23*(.5+.5*sin(cycle*2.0+fi)));
            float petal=dfBox(q,vec2(halfWidth,halfLength),max(.002,radius));
            vec3 pigment=dfGoogle(i);
            if(i==4)pigment=mix(dfBlue,dfPaper,.50);
            if(i==5)pigment=mix(dfGreen,dfPaper,.48);
            dfPaint(ink,petal,pigment,network);
            float inset=dfBox(q-vec2(0,-halfLength*.48),vec2(halfWidth*.39,halfLength*.20),min(halfWidth*.38,halfLength*.19));
            dfPaint(ink,max(petal,inset),mix(pigment,dfPaper,.47),network*(.36+.18*detail));
        }
        if(float(i)<2.0+4.0*detail){
            float connection=dfWindow(11.0+fi*.24,12.2+fi*.24,16.7,18.4,seconds);
            if(connection>0.0){
                vec2 tip=hub+direction*(.137+.164*grow);
                vec2 next=hub+vec2(cos(a+dfTau/6.0),sin(a+dfTau/6.0))*(.137+.164*grow);
                dfLine(ink,p,tip,next,.0022,wire,connection*.55);
                float transit=fract(seconds/4.0+fi/6.0);
                dfPaint(ink,length(p-mix(tip,next,dfEase(.05,.95,transit)))-.006,dfGoogle(i),connection);
            }
        }
        float pulse=dfWindow(4.0+fi*.65,4.5+fi*.65,6.6+fi*.65,7.1+fi*.65,seconds);
        if(pulse>0.0)dfPaint(ink,length(p-mix(hub,node,dfEase(4.2+fi*.65,6.5+fi*.65,seconds)))-.008,dfPaper,pulse);
    }
    }
    float core=network*(1.0-event);
    if(core>0.0){
    vec2 coreP=rotatePoint(p-hub,.10*flow*sin(cycle*4.0));
    dfPaint(ink,dfCookie(coreP,.047,6.0,.10+.045*sin(cycle*2.0)),dfBlue,core);
    dfPaint(ink,dfCookie(coreP,.025,4.0,.13),dfPaper,core);
    dfPaint(ink,length(p-hub)-.009,dfYellow,core);
    }
    if(title>0.0){
    float titleSettle=dfSpring(19.0,21.2,seconds);
    dfTextFit(ink,p,vec2(0,-.028+.025*(1.0-titleSettle)),.143,.79,10,dfPaper,title);
    dfTextFit(ink,p,vec2(0,.087),.042,.69,3,dfPaleBlue,title);
    }
    // The seed is the same closed shape at both ends of the 32-second loop.
    float breath=1.0+.05*flow*sin(cycle*4.0);
    dfPaint(ink,dfCookie(rotatePoint(p-seed,.07*sin(cycle*2.0)),.026*breath,4.0,.10),dfBlue);
    dfPaint(ink,length(p-seed)-.009,dfPaper);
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
