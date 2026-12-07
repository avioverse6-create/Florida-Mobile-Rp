#include "hud_renderer.h"

#include <GLES3/gl3.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace florida::render {
namespace {
constexpr float kPi = 3.14159265358979323846F;
struct Vertex { float x, y, r, g, b, a; };
struct RadarVertex { float x,y,u,v; };

GLuint compile(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok != GL_TRUE) { glDeleteShader(shader); return 0; }
    return shader;
}

const char* kVertexShader = R"(#version 300 es
layout(location=0) in vec2 aPosition;
layout(location=1) in vec4 aColor;
uniform vec2 uViewport;
out vec4 vColor;
void main() {
    vec2 p = vec2(aPosition.x / uViewport.x * 2.0 - 1.0,
                  1.0 - aPosition.y / uViewport.y * 2.0);
    gl_Position = vec4(p, 0.0, 1.0);
    vColor = aColor;
})";
const char* kFragmentShader = R"(#version 300 es
precision mediump float;
in vec4 vColor;
out vec4 outColor;
void main() { outColor = vColor; })";


const char* kRadarVertexShader=R"(#version 300 es
layout(location=0) in vec2 aPosition;
layout(location=1) in vec2 aUv;
uniform vec2 uViewport;
out vec2 vLocal;
void main() {
    vec2 p=vec2(aPosition.x/uViewport.x*2.0-1.0,
                1.0-aPosition.y/uViewport.y*2.0);
    gl_Position=vec4(p,0.0,1.0);
    vLocal=aUv*2.0-1.0;
})";
const char* kRadarFragmentShader=R"(#version 300 es
precision highp float;
in vec2 vLocal;
uniform sampler2D uRadarAtlas;
uniform vec2 uPlayerWorld;
uniform float uHeading;
uniform float uRange;
out vec4 outColor;
void main() {
    if(dot(vLocal,vLocal)>1.0) discard;
    float a=radians(uHeading);
    float c=cos(a),s=sin(a);
    float wx=uPlayerWorld.x+(vLocal.x*c-vLocal.y*s)*uRange;
    float wy=uPlayerWorld.y+(-vLocal.x*s-vLocal.y*c)*uRange;
    vec2 uv=vec2((wx+3000.0)/6000.0,(3000.0-wy)/6000.0);
    if(any(lessThan(uv,vec2(0.0)))||any(greaterThan(uv,vec2(1.0)))) {
        outColor=vec4(0.12,0.15,0.16,0.95);
    } else {
        vec4 tile=texture(uRadarAtlas,uv);
        outColor=vec4(tile.rgb,0.96);
    }
})";

using Glyph = std::array<unsigned char, 7>;
Glyph glyph(char c) {
    switch (c) {
        case '0': return {14,17,19,21,25,17,14};
        case '1': return {4,12,4,4,4,4,14};
        case '2': return {14,17,1,2,4,8,31};
        case '3': return {30,1,1,14,1,1,30};
        case '4': return {2,6,10,18,31,2,2};
        case '5': return {31,16,16,30,1,1,30};
        case '6': return {6,8,16,30,17,17,14};
        case '7': return {31,1,2,4,8,8,8};
        case '8': return {14,17,17,14,17,17,14};
        case '9': return {14,17,17,15,1,2,12};
        case '$': return {4,15,20,14,5,30,4};
        case ':': return {0,4,4,0,4,4,0};
        case '-': return {0,0,0,31,0,0,0};
        case 'H': return {17,17,17,31,17,17,17};
        case 'P': return {30,17,17,30,16,16,16};
        case 'A': return {14,17,17,31,17,17,17};
        case 'R': return {30,17,17,30,20,18,17};
        case 'M': return {17,27,21,21,17,17,17};
        case 'O': return {14,17,17,17,17,17,14};
        case 'N': return {17,25,25,21,19,19,17};
        case 'E': return {31,16,16,30,16,16,31};
        case 'W': return {17,17,17,21,21,21,10};
        case 'C': return {14,17,16,16,16,17,14};
        case 'F': return {31,16,16,30,16,16,16};
        case 'S': return {15,16,16,14,1,1,30};
        case 'J': return {7,2,2,2,2,18,12};
        case 'V': return {17,17,17,17,10,10,4};
        case ' ': return {0,0,0,0,0,0,0};
        default: return {0,0,0,0,0,0,0};
    }
}

class Batch {
public:
    explicit Batch(std::vector<Vertex>& output) : v(output) {}
    std::vector<Vertex>& v;
    void quad(float x,float y,float w,float h,float r,float g,float b,float a=1) {
        const Vertex p0{x,y,r,g,b,a}, p1{x+w,y,r,g,b,a};
        const Vertex p2{x+w,y+h,r,g,b,a}, p3{x,y+h,r,g,b,a};
        v.insert(v.end(),{p0,p1,p2,p0,p2,p3});
    }
    void circle(float cx,float cy,float radius,float r,float g,float b,float a=1) {
        constexpr int n=36;
        for(int i=0;i<n;++i) {
            const float a0=2*kPi*i/n, a1=2*kPi*(i+1)/n;
            const Vertex c{cx,cy,r,g,b,a};
            const Vertex p0{cx+std::cos(a0)*radius,cy+std::sin(a0)*radius,r,g,b,a};
            const Vertex p1{cx+std::cos(a1)*radius,cy+std::sin(a1)*radius,r,g,b,a};
            v.insert(v.end(),{c,p0,p1});
        }
    }
    void triangle(float x1,float y1,float x2,float y2,float x3,float y3,float r,float g,float b,float a=1) {
        v.insert(v.end(),{{x1,y1,r,g,b,a},{x2,y2,r,g,b,a},{x3,y3,r,g,b,a}});
    }
    void ring(float cx,float cy,float radius,float thickness,float r,float g,float b,float a=1) {
        constexpr int n=36;
        for(int i=0;i<n;++i) {
            const float a0=2*kPi*i/n, a1=2*kPi*(i+1)/n;
            const float ri=radius-thickness;
            const Vertex p0{cx+std::cos(a0)*ri,cy+std::sin(a0)*ri,r,g,b,a};
            const Vertex p1{cx+std::cos(a0)*radius,cy+std::sin(a0)*radius,r,g,b,a};
            const Vertex p2{cx+std::cos(a1)*radius,cy+std::sin(a1)*radius,r,g,b,a};
            const Vertex p3{cx+std::cos(a1)*ri,cy+std::sin(a1)*ri,r,g,b,a};
            v.insert(v.end(),{p0,p1,p2,p0,p2,p3});
        }
    }
    void line(float x1,float y1,float x2,float y2,float thickness,float r,float g,float b,float a=1) {
        const float dx=x2-x1,dy=y2-y1;
        const float len=std::sqrt(dx*dx+dy*dy);
        if(len<0.001F)return;
        const float nx=-dy/len*thickness*0.5F,ny=dx/len*thickness*0.5F;
        const Vertex p0{x1+nx,y1+ny,r,g,b,a},p1{x2+nx,y2+ny,r,g,b,a};
        const Vertex p2{x2-nx,y2-ny,r,g,b,a},p3{x1-nx,y1-ny,r,g,b,a};
        v.insert(v.end(),{p0,p1,p2,p0,p2,p3});
    }
    void text(const std::string& s,float x,float y,float scale,float r,float g,float b) {
        float cursor=x;
        for(char c:s) {
            const auto bits=glyph(c);
            for(int row=0;row<7;++row)
                for(int col=0;col<5;++col)
                    if(bits[row]&(1U<<(4-col)))
                        quad(cursor+col*scale,y+row*scale,scale,scale,r,g,b,1);
            cursor+=6*scale;
        }
    }
};

void bar(Batch& b,float x,float y,float width,float value,
         float r,float g,float blue) {
    b.quad(x,y,width,7,0.02F,0.02F,0.02F,0.78F);
    b.quad(x+1,y+1,(width-2)*std::clamp(value,0.0F,1.0F),5,r,g,blue,0.98F);
}
} // namespace

bool HudRenderer::initialize() {
    if(program_) return true;
    const GLuint vs=compile(GL_VERTEX_SHADER,kVertexShader);
    const GLuint fs=compile(GL_FRAGMENT_SHADER,kFragmentShader);
    if(!vs||!fs) { if(vs)glDeleteShader(vs); if(fs)glDeleteShader(fs); return false; }
    program_=glCreateProgram();
    glAttachShader(program_,vs); glAttachShader(program_,fs);
    glLinkProgram(program_);
    glDeleteShader(vs); glDeleteShader(fs);
    GLint linked=GL_FALSE; glGetProgramiv(program_,GL_LINK_STATUS,&linked);
    if(linked!=GL_TRUE) { glDeleteProgram(program_); program_=0; return false; }
    viewportLocation_=glGetUniformLocation(program_,"uViewport");
    glGenBuffers(1,&vertexBuffer_);
    if(vertexBuffer_==0) {
        glDeleteProgram(program_);
        program_=0;
        viewportLocation_=-1;
        return false;
    }
    return true;
}

bool HudRenderer::setRadarAtlas(std::uint32_t width,std::uint32_t height,
    std::span<const std::byte> rgba) {
    if(radarTexture_)return true;
    if(width==0U||height==0U||
       rgba.size()!=static_cast<std::size_t>(width)*height*4U||
       !initialize())return false;
    const GLuint vs=compile(GL_VERTEX_SHADER,kRadarVertexShader);
    const GLuint fs=compile(GL_FRAGMENT_SHADER,kRadarFragmentShader);
    if(!vs||!fs) {
        if(vs)glDeleteShader(vs);
        if(fs)glDeleteShader(fs);
        return false;
    }
    radarProgram_=glCreateProgram();
    glAttachShader(radarProgram_,vs);
    glAttachShader(radarProgram_,fs);
    glLinkProgram(radarProgram_);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint linked=GL_FALSE;
    glGetProgramiv(radarProgram_,GL_LINK_STATUS,&linked);
    if(linked!=GL_TRUE) {
        glDeleteProgram(radarProgram_);
        radarProgram_=0;
        return false;
    }
    radarViewportLocation_=glGetUniformLocation(radarProgram_,"uViewport");
    radarPlayerLocation_=glGetUniformLocation(radarProgram_,"uPlayerWorld");
    radarHeadingLocation_=glGetUniformLocation(radarProgram_,"uHeading");
    radarRangeLocation_=glGetUniformLocation(radarProgram_,"uRange");
    radarSamplerLocation_=glGetUniformLocation(radarProgram_,"uRadarAtlas");
    glGenBuffers(1,&radarBuffer_);
    glGenTextures(1,&radarTexture_);
    if(!radarBuffer_||!radarTexture_) {
        if(radarBuffer_)glDeleteBuffers(1,&radarBuffer_);
        if(radarTexture_)glDeleteTextures(1,&radarTexture_);
        glDeleteProgram(radarProgram_);
        radarBuffer_=radarTexture_=radarProgram_=0;
        return false;
    }
    glBindTexture(GL_TEXTURE_2D,radarTexture_);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,static_cast<GLsizei>(width),
        static_cast<GLsizei>(height),0,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT,4);
    glBindTexture(GL_TEXTURE_2D,0);
    if(glGetError()!=GL_NO_ERROR) {
        reset();
        return false;
    }
    return true;
}

void HudRenderer::draw(const HudState& hud,const PlayerState& player,int width,int height) {
    if(width<=0||height<=0||!initialize()) return;
    static thread_local std::vector<Vertex> frameVertices;
    frameVertices.clear();
    if(frameVertices.capacity()<8192) frameVertices.reserve(8192);
    Batch b(frameVertices);
    const float scale=std::clamp(width/420.0F,0.72F,1.25F);
    const float radarR=68.0F*scale;
    const float rx=radarR+19.0F*scale, ry=height-radarR-20.0F*scale;
    if(hud.showRadar) {
        if(radarTexture_&&radarProgram_&&radarBuffer_) {
            const float r=radarR-2.0F*scale;
            const RadarVertex mapQuad[]={
                {rx-r,ry-r,0,0},{rx+r,ry-r,1,0},{rx+r,ry+r,1,1},
                {rx-r,ry-r,0,0},{rx+r,ry+r,1,1},{rx-r,ry+r,0,1}
            };
            glUseProgram(radarProgram_);
            glUniform2f(radarViewportLocation_,static_cast<float>(width),static_cast<float>(height));
            glUniform2f(radarPlayerLocation_,player.x,player.y);
            glUniform1f(radarHeadingLocation_,player.heading);
            glUniform1f(radarRangeLocation_,245.0F);
            glUniform1i(radarSamplerLocation_,0);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D,radarTexture_);
            glBindBuffer(GL_ARRAY_BUFFER,radarBuffer_);
            glBufferData(GL_ARRAY_BUFFER,sizeof(mapQuad),mapQuad,GL_STREAM_DRAW);
            glEnableVertexAttribArray(0);glEnableVertexAttribArray(1);
            glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,sizeof(RadarVertex),reinterpret_cast<void*>(0));
            glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(RadarVertex),reinterpret_cast<void*>(2*sizeof(float)));
            glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
            glDisable(GL_DEPTH_TEST);
            glDrawArrays(GL_TRIANGLES,0,6);
            glEnable(GL_DEPTH_TEST);glDisable(GL_BLEND);
            glDisableVertexAttribArray(0);glDisableVertexAttribArray(1);
            glBindBuffer(GL_ARRAY_BUFFER,0);glBindTexture(GL_TEXTURE_2D,0);
            glUseProgram(0);
        } else {
            b.circle(rx,ry,radarR,0.015F,0.025F,0.03F,0.78F);
            b.ring(rx,ry,radarR*0.62F,1.0F*scale,0.45F,0.52F,0.48F,0.42F);
            b.quad(rx-radarR*0.78F,ry-0.5F*scale,radarR*1.56F,1.0F*scale,0.65F,0.68F,0.62F,0.16F);
            b.quad(rx-0.5F*scale,ry-radarR*0.78F,1.0F*scale,radarR*1.56F,0.65F,0.68F,0.62F,0.16F);
        }
        b.ring(rx,ry,radarR,3.0F*scale,0.86F,0.88F,0.90F,0.92F);
        // Player arrow stays at the center while the real radar tiles rotate under it.
        b.triangle(rx,ry-8.0F*scale,rx-5.0F*scale,ry+6.0F*scale,
            rx+5.0F*scale,ry+6.0F*scale,0.96F,0.98F,1.0F,1.0F);
        b.ring(rx,ry,7.0F*scale,1.0F*scale,0.02F,0.03F,0.04F,0.95F);
    }

    // San Andreas Definitive Edition-style status layout: floating HUD elements,
    // no opaque panel. Mobile touch controls are drawn separately below.
    const float right=width-18.0F*scale;
    char money[32]; std::snprintf(money,sizeof(money),"$%d",hud.displayedMoney);
    const float moneyScale=2.25F*scale;
    const float moneyWidth=static_cast<float>(std::char_traits<char>::length(money))*6.0F*moneyScale;
    const float moneyX=right-moneyWidth;
    // Dark offset gives the bright green cash counter the crisp DE-style edge.
    b.text(money,moneyX+1.4F*scale,14.4F*scale, moneyScale,0.015F,0.02F,0.02F);
    b.text(money,moneyX,13.0F*scale,moneyScale,0.40F,0.96F,0.48F);

    const unsigned minutes=hud.gameMinutes%1440U;
    char clock[8]; std::snprintf(clock,sizeof(clock),"%02u:%02u",minutes/60U,minutes%60U);
    b.text(clock,right-36.0F*scale,43.0F*scale,1.05F*scale,0.015F,0.02F,0.02F);
    b.text(clock,right-37.0F*scale,42.0F*scale,1.05F*scale,0.96F,0.96F,0.94F);

    // Weapon slot and silhouette; icon art can be replaced by the corresponding
    // game texture when a licensed asset pack is available.
    const float weaponX=right-15.0F*scale, weaponY=72.0F*scale;
    b.circle(weaponX,weaponY,15.0F*scale,0.02F,0.025F,0.03F,0.28F);
    b.quad(weaponX-10.0F*scale,weaponY-1.5F*scale,19.0F*scale,3.8F*scale,0.93F,0.94F,0.92F,0.98F);
    b.quad(weaponX-2.0F*scale,weaponY-5.0F*scale,3.5F*scale,12.0F*scale,0.93F,0.94F,0.92F,0.98F);

    // Health and armor bars sit directly beneath the clock/weapon row.
    const float barW=118.0F*scale, barX=right-barW;
    b.quad(barX-1.0F*scale,91.0F*scale,barW+2.0F*scale,8.0F*scale,0.01F,0.01F,0.01F,0.78F);
    bar(b,barX,92.0F*scale,barW,player.health/100.0F,0.88F,0.12F,0.10F);
    if(player.armor>0.0F) {
        b.quad(barX-1.0F*scale,103.0F*scale,barW+2.0F*scale,8.0F*scale,0.01F,0.01F,0.01F,0.78F);
        bar(b,barX,104.0F*scale,barW,player.armor/100.0F,0.24F,0.58F,0.91F);
    }

    // Wanted level: six-point star indicators, shown only while wanted.
    const unsigned stars=std::min<unsigned>(hud.wantedLevel,6U);
    for(unsigned i=0;i<stars;++i) {
        const float sx=right-(stars-i)*13.0F*scale;
        const float sy=119.0F*scale, r=5.0F*scale;
        b.triangle(sx,sy-r,sx-r*0.42F,sy+r*0.45F,sx+r*0.42F,sy+r*0.45F,
                   1.0F,0.82F,0.18F,1.0F);
        b.triangle(sx-r*0.9F,sy-r*0.1F,sx+r*0.9F,sy-r*0.1F,sx,sy+r*0.8F,
                   1.0F,0.82F,0.18F,1.0F);
    }

    // Left floating analog stick. The thumb knob follows the live input vector.
    const float stickX=width*0.17F,stickY=height*0.74F;
    const float stickR=std::min(width,height)*0.14F;
    b.circle(stickX,stickY,stickR,0.025F,0.035F,0.045F,0.30F);
    b.ring(stickX,stickY,stickR,2.0F*scale,0.88F,0.90F,0.92F,0.42F);
    b.ring(stickX,stickY,stickR*0.54F,1.0F*scale,0.86F,0.88F,0.90F,0.20F);
    const float knobX=stickX+player.moveInputX*stickR*0.58F;
    const float knobY=stickY-player.moveInputY*stickR*0.58F;
    b.circle(knobX,knobY,stickR*0.36F,0.72F,0.76F,0.80F,0.26F);
    b.ring(knobX,knobY,stickR*0.36F,1.5F*scale,0.94F,0.95F,0.96F,0.62F);

    // Right-side action cluster with pictograms instead of debug letters.
    const float buttonR=std::min(width,height)*0.065F;
    const std::array<std::array<float,2>,6> buttons{{
        {{width*0.90F,height*0.68F}}, // fire
        {{width*0.75F,height*0.68F}}, // aim
        {{width*0.90F,height*0.48F}}, // punch
        {{width*0.75F,height*0.48F}}, // camera
        {{width*0.75F,height*0.88F}}, // jump
        {{width*0.90F,height*0.88F}}  // sprint
    }};
    for(const auto& p:buttons) {
        b.circle(p[0],p[1],buttonR,0.035F,0.045F,0.055F,0.38F);
        b.ring(p[0],p[1],buttonR,1.6F*scale,0.91F,0.92F,0.94F,0.64F);
    }
    // Fire / aim reticles.
    const float fx=buttons[0][0],fy=buttons[0][1];
    b.ring(fx,fy,buttonR*0.42F,1.8F*scale,1,1,1,0.92F);
    b.line(fx-buttonR*0.72F,fy,fx+buttonR*0.72F,fy,1.3F*scale,1,1,1,0.9F);
    b.line(fx,fy-buttonR*0.72F,fx,fy+buttonR*0.72F,1.3F*scale,1,1,1,0.9F);
    const float ax=buttons[1][0],ay=buttons[1][1];
    b.ring(ax,ay,buttonR*0.50F,2.0F*scale,0.95F,0.95F,0.95F,0.92F);
    b.circle(ax,ay,2.2F*scale,1,1,1,0.95F);
    // Punch / melee fist glyph.
    const float px=buttons[2][0],py=buttons[2][1];
    b.quad(px-buttonR*0.38F,py-buttonR*0.12F,buttonR*0.70F,buttonR*0.34F,0.94F,0.95F,0.96F,0.92F);
    b.quad(px-buttonR*0.26F,py-buttonR*0.36F,buttonR*0.14F,buttonR*0.32F,0.94F,0.95F,0.96F,0.92F);
    b.quad(px-buttonR*0.04F,py-buttonR*0.39F,buttonR*0.14F,buttonR*0.35F,0.94F,0.95F,0.96F,0.92F);
    b.quad(px+buttonR*0.18F,py-buttonR*0.30F,buttonR*0.14F,buttonR*0.28F,0.94F,0.95F,0.96F,0.92F);
    // Camera glyph.
    const float cx=buttons[3][0],cy=buttons[3][1];
    b.quad(cx-buttonR*0.46F,cy-buttonR*0.27F,buttonR*0.92F,buttonR*0.56F,0.93F,0.94F,0.95F,0.94F);
    b.circle(cx,cy,buttonR*0.19F,0.08F,0.09F,0.10F,1.0F);
    b.ring(cx,cy,buttonR*0.19F,1.2F*scale,0.08F,0.09F,0.10F,1.0F);
    // Jump arrow.
    const float jx=buttons[4][0],jy=buttons[4][1];
    b.line(jx,jy+buttonR*0.40F,jx,jy-buttonR*0.35F,2.8F*scale,1,1,1,0.95F);
    b.line(jx,jy-buttonR*0.35F,jx-buttonR*0.28F,jy-buttonR*0.05F,2.8F*scale,1,1,1,0.95F);
    b.line(jx,jy-buttonR*0.35F,jx+buttonR*0.28F,jy-buttonR*0.05F,2.8F*scale,1,1,1,0.95F);
    // Sprint: paired forward chevrons.
    const float sx=buttons[5][0],sy=buttons[5][1];
    for(int n=0;n<2;++n) {
        const float ox=(n-0.5F)*buttonR*0.36F;
        b.line(sx+ox-buttonR*0.18F,sy-buttonR*0.28F,sx+ox+buttonR*0.18F,sy,2.8F*scale,1,1,1,0.95F);
        b.line(sx+ox+buttonR*0.18F,sy,sx+ox-buttonR*0.18F,sy+buttonR*0.28F,2.8F*scale,1,1,1,0.95F);
    }

    glUseProgram(program_);
    glUniform2f(viewportLocation_,static_cast<float>(width),static_cast<float>(height));
    glBindBuffer(GL_ARRAY_BUFFER,vertexBuffer_);
    glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(b.v.size()*sizeof(Vertex)),
                 b.v.data(),GL_STREAM_DRAW);
    glEnableVertexAttribArray(0); glEnableVertexAttribArray(1);
    glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(0));
    glVertexAttribPointer(1,4,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(2*sizeof(float)));
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST); glDrawArrays(GL_TRIANGLES,0,static_cast<GLsizei>(b.v.size()));
    glEnable(GL_DEPTH_TEST); glDisable(GL_BLEND);
    glDisableVertexAttribArray(0); glDisableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER,0); glUseProgram(0);
}

void HudRenderer::reset() {
    if(vertexBuffer_) glDeleteBuffers(1,&vertexBuffer_);
    if(radarBuffer_) glDeleteBuffers(1,&radarBuffer_);
    if(radarTexture_) glDeleteTextures(1,&radarTexture_);
    if(radarProgram_) glDeleteProgram(radarProgram_);
    if(program_) glDeleteProgram(program_);
    vertexBuffer_=radarBuffer_=radarTexture_=program_=radarProgram_=0;
    viewportLocation_=radarViewportLocation_=radarPlayerLocation_=-1;
    radarHeadingLocation_=radarRangeLocation_=radarSamplerLocation_=-1;
}

} // namespace florida::render
