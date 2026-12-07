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
        b.circle(rx,ry,radarR,0.015F,0.025F,0.03F,0.78F);
        b.ring(rx,ry,radarR,3.0F*scale,0.85F,0.85F,0.85F,0.92F);
        b.ring(rx,ry,radarR*0.62F,1.0F*scale,0.45F,0.52F,0.48F,0.42F);
        b.quad(rx-radarR*0.78F,ry-0.5F*scale,radarR*1.56F,1.0F*scale,0.65F,0.68F,0.62F,0.22F);
        b.quad(rx-0.5F*scale,ry-radarR*0.78F,1.0F*scale,radarR*1.56F,0.65F,0.68F,0.62F,0.22F);
        // Player arrow points toward the current heading.
        const float a=player.heading*kPi/180.0F;
        const float px=rx+std::sin(a)*radarR*0.18F;
        const float py=ry-std::cos(a)*radarR*0.18F;
        b.circle(px,py,4.2F*scale,0.35F,0.95F,0.45F,1);
        b.ring(px,py,6.0F*scale,1.0F*scale,0.03F,0.03F,0.03F,1);
    }

    // Upper-right classic SA-style money and clock panel.
    const float right=width-18.0F*scale;
    char money[32]; std::snprintf(money,sizeof(money),"$%d",hud.displayedMoney);
    const float moneyScale=2.2F*scale;
    const float moneyWidth=static_cast<float>(std::char_traits<char>::length(money))*6.0F*moneyScale;
    b.text(money,right-moneyWidth,24.0F*scale,moneyScale,0.25F,0.95F,0.32F);
    const unsigned minutes=hud.gameMinutes%1440U;
    char clock[8]; std::snprintf(clock,sizeof(clock),"%02u:%02u",minutes/60U,minutes%60U);
    const float clockWidth=6.0F*scale*6.0F;
    b.text(clock,right-clockWidth,48.0F*scale,scale,1,1,1);
    b.text("HP",right-55.0F*scale,70.0F*scale,scale,1,1,1);
    bar(b,right-29.0F*scale,70.0F*scale,29.0F*scale,player.health/100.0F,0.9F,0.12F,0.1F);
    if(player.armor>0) {
        b.text("AR",right-55.0F*scale,82.0F*scale,scale,0.75F,0.85F,1);
        bar(b,right-29.0F*scale,82.0F*scale,29.0F*scale,player.armor/100.0F,0.25F,0.55F,0.95F);
    }
    b.circle(right-13.0F*scale,108.0F*scale,10.0F*scale,0.12F,0.12F,0.12F,0.9F);
    b.text("W",right-17.0F*scale,104.0F*scale,scale,1,1,1);

    // Transparent touch targets: visible enough to teach controls, not opaque over the scene.
    const float buttonR=25.0F*scale;
    const std::array<std::array<float,2>,7> buttons{{
        {{width*0.90F,height*0.25F}}, // fire
        {{width*0.70F,height*0.25F}}, // aim
        {{width*0.90F,height*0.55F}}, // punch
        {{width*0.70F,height*0.55F}}, // camera
        {{width*0.70F,height*0.86F}}, // jump
        {{width*0.90F,height*0.86F}}, // sprint
        {{width*0.52F,height*0.86F}}  // enter vehicle
    }};
    const std::array<const char*,7> labels{{"F","A","P","C","J","S","V"}};
    for(std::size_t i=0;i<buttons.size();++i) {
        b.circle(buttons[i][0],buttons[i][1],buttonR,0.035F,0.045F,0.055F,0.48F);
        b.ring(buttons[i][0],buttons[i][1],buttonR,1.5F*scale,0.9F,0.9F,0.9F,0.7F);
        b.text(labels[i],buttons[i][0]-2.5F*scale,buttons[i][1]-3.5F*scale,scale,1,1,1);
    }
    // Four-way movement pad, separated from the radar.
    const float dx=width*0.205F, dy=height*0.56F;
    b.circle(dx,dy,34.0F*scale,0.02F,0.03F,0.04F,0.24F);
    b.ring(dx,dy,34.0F*scale,1.2F*scale,0.9F,0.9F,0.9F,0.36F);
    b.quad(dx-3.0F*scale,dy-25.0F*scale,6.0F*scale,17.0F*scale,0.9F,0.9F,0.9F,0.58F);
    b.quad(dx-3.0F*scale,dy+8.0F*scale,6.0F*scale,17.0F*scale,0.9F,0.9F,0.9F,0.58F);
    b.quad(dx-25.0F*scale,dy-3.0F*scale,17.0F*scale,6.0F*scale,0.9F,0.9F,0.9F,0.58F);
    b.quad(dx+8.0F*scale,dy-3.0F*scale,17.0F*scale,6.0F*scale,0.9F,0.9F,0.9F,0.58F);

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
    if(program_) glDeleteProgram(program_);
    vertexBuffer_=0; program_=0; viewportLocation_=-1;
}

} // namespace florida::render
