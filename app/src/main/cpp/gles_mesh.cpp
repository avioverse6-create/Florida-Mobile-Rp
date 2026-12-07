#include "gles_mesh.h"

#include <cstddef>
#include <limits>

namespace florida::render {
namespace {
GLuint compileShader(GLenum type,const char* source,std::string* error) {
    const GLuint shader=glCreateShader(type);
    if(!shader){if(error)*error="glCreateShader failed";return 0;}
    glShaderSource(shader,1,&source,nullptr); glCompileShader(shader);
    GLint ok=GL_FALSE; glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    if(ok==GL_TRUE)return shader;
    GLint length=0; glGetShaderiv(shader,GL_INFO_LOG_LENGTH,&length);
    std::string log(static_cast<std::size_t>(length>1?length:1),'\0');
    glGetShaderInfoLog(shader,length,nullptr,log.data());
    if(error)*error="Shader compilation failed: "+log;
    glDeleteShader(shader); return 0;
}
GLuint createProgram(std::string* error) {
    static constexpr char vsSource[]=R"(#version 300 es
layout(location=0) in vec3 aPosition;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec2 aUv;
uniform mat4 uMvp;
out float vLight;
out vec2 vUv;
void main(){
 vec3 n=normalize(aNormal);
 vec3 lightDir=normalize(vec3(-0.35,0.75,0.55));
 vLight=0.28+0.72*max(dot(n,lightDir),0.0);
 vUv=aUv; gl_Position=uMvp*vec4(aPosition,1.0);
})";
    static constexpr char fsSource[]=R"(#version 300 es
precision mediump float;
in float vLight; in vec2 vUv;
uniform vec3 uTint; uniform sampler2D uTexture; uniform int uUseTexture;
out vec4 outColor;
void main(){
 vec4 texel=(uUseTexture!=0)?texture(uTexture,vUv):vec4(1.0);
 if(texel.a<0.45) discard;
 outColor=vec4(uTint*texel.rgb*vLight,1.0);
})";
    const GLuint vs=compileShader(GL_VERTEX_SHADER,vsSource,error); if(!vs)return 0;
    const GLuint fs=compileShader(GL_FRAGMENT_SHADER,fsSource,error);
    if(!fs){glDeleteShader(vs);return 0;}
    const GLuint program=glCreateProgram();
    if(!program){glDeleteShader(vs);glDeleteShader(fs);if(error)*error="glCreateProgram failed";return 0;}
    glAttachShader(program,vs);glAttachShader(program,fs);glLinkProgram(program);
    glDeleteShader(vs);glDeleteShader(fs);
    GLint ok=GL_FALSE;glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if(ok==GL_TRUE)return program;
    GLint length=0;glGetProgramiv(program,GL_INFO_LOG_LENGTH,&length);
    std::string log(static_cast<std::size_t>(length>1?length:1),'\0');
    glGetProgramInfoLog(program,length,nullptr,log.data());
    if(error)*error="Shader link failed: "+log;
    glDeleteProgram(program);return 0;
}
}

bool GlesMesh::upload(const std::vector<MeshVertex>& vertices,
                      const std::vector<std::uint32_t>& indices,
                      const std::vector<MeshRange>& ranges,std::string* error) {
    reset();
    if(vertices.empty()||indices.empty()){if(error)*error="Cannot upload an empty mesh";return false;}
    if(indices.size()>static_cast<std::size_t>(std::numeric_limits<GLsizei>::max())||
       vertices.size()>std::numeric_limits<std::size_t>::max()/sizeof(MeshVertex)||
       indices.size()>std::numeric_limits<std::size_t>::max()/sizeof(std::uint32_t)){
        if(error)*error="Mesh exceeds OpenGL buffer size limits";return false;
    }
    for(const auto index:indices)if(index>=vertices.size()){
        if(error)*error="Mesh index references a missing vertex";return false;
    }
    for(const auto& range:ranges)if(range.firstIndex>indices.size()||
       range.indexCount>indices.size()-range.firstIndex||
       range.indexCount>static_cast<std::size_t>(std::numeric_limits<GLsizei>::max())){
        if(error)*error="Mesh draw range is outside the index buffer";return false;
    }
    program_=createProgram(error);if(!program_){reset();return false;}
    mvpLocation_=glGetUniformLocation(program_,"uMvp");
    tintLocation_=glGetUniformLocation(program_,"uTint");
    textureLocation_=glGetUniformLocation(program_,"uTexture");
    useTextureLocation_=glGetUniformLocation(program_,"uUseTexture");
    if(mvpLocation_<0||tintLocation_<0||textureLocation_<0||useTextureLocation_<0){
        if(error)*error="Required mesh shader uniforms are unavailable";reset();return false;
    }
    glGenVertexArrays(1,&vao_);glGenBuffers(1,&vertexBuffer_);glGenBuffers(1,&indexBuffer_);
    if(!vao_||!vertexBuffer_||!indexBuffer_){if(error)*error="OpenGL object allocation failed";reset();return false;}
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER,vertexBuffer_);
    glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(vertices.size()*sizeof(MeshVertex)),vertices.data(),GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,indexBuffer_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,static_cast<GLsizeiptr>(indices.size()*sizeof(std::uint32_t)),indices.data(),GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(MeshVertex),reinterpret_cast<const void*>(offsetof(MeshVertex,position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(MeshVertex),reinterpret_cast<const void*>(offsetof(MeshVertex,normal)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(MeshVertex),reinterpret_cast<const void*>(offsetof(MeshVertex,uv)));
    glBindVertexArray(0);
    const GLenum glError=glGetError();
    if(glError!=GL_NO_ERROR){if(error)*error="OpenGL rejected mesh buffer upload (error "+std::to_string(glError)+")";reset();return false;}
    indexCount_=static_cast<GLsizei>(indices.size());ranges_=ranges;return true;
}

void GlesMesh::draw(const std::array<float,16>& mvp,const std::array<float,3>& tint,GLuint texture) const {
    if(!ready())return;
    glUseProgram(program_);glUniformMatrix4fv(mvpLocation_,1,GL_FALSE,mvp.data());
    glUniform3fv(tintLocation_,1,tint.data());glUniform1i(textureLocation_,0);
    glUniform1i(useTextureLocation_,texture?1:0);glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D,texture);glBindVertexArray(vao_);
    if(ranges_.empty())glDrawElements(GL_TRIANGLES,indexCount_,GL_UNSIGNED_INT,nullptr);
    else for(const auto& range:ranges_)if(range.indexCount){
        const auto offset=range.firstIndex*sizeof(std::uint32_t);
        glDrawElements(GL_TRIANGLES,static_cast<GLsizei>(range.indexCount),GL_UNSIGNED_INT,reinterpret_cast<const void*>(offset));
    }
    glBindVertexArray(0);if(texture)glBindTexture(GL_TEXTURE_2D,0);
}

void GlesMesh::drawMaterials(const std::array<float,16>& mvp,
    const std::vector<std::array<float,3>>& tints,const std::vector<GLuint>& textures) const {
    if(!ready())return;
    glUseProgram(program_);glUniformMatrix4fv(mvpLocation_,1,GL_FALSE,mvp.data());
    glUniform1i(textureLocation_,0);glActiveTexture(GL_TEXTURE0);glBindVertexArray(vao_);
    if(ranges_.empty()){
        const std::array<float,3> white{1,1,1};glUniform3fv(tintLocation_,1,white.data());
        glUniform1i(useTextureLocation_,0);glBindTexture(GL_TEXTURE_2D,0);
        glDrawElements(GL_TRIANGLES,indexCount_,GL_UNSIGNED_INT,nullptr);
    } else for(const auto& range:ranges_){
        if(!range.indexCount)continue;
        const auto material=static_cast<std::size_t>(range.materialIndex);
        const auto& tint=material<tints.size()?tints[material]:std::array<float,3>{1,1,1};
        const GLuint texture=material<textures.size()?textures[material]:0;
        glUniform3fv(tintLocation_,1,tint.data());glUniform1i(useTextureLocation_,texture?1:0);
        glBindTexture(GL_TEXTURE_2D,texture);
        const auto offset=range.firstIndex*sizeof(std::uint32_t);
        glDrawElements(GL_TRIANGLES,static_cast<GLsizei>(range.indexCount),GL_UNSIGNED_INT,reinterpret_cast<const void*>(offset));
    }
    glBindVertexArray(0);glBindTexture(GL_TEXTURE_2D,0);
}

void GlesMesh::reset(){
    if(indexBuffer_)glDeleteBuffers(1,&indexBuffer_);
    if(vertexBuffer_)glDeleteBuffers(1,&vertexBuffer_);
    if(vao_)glDeleteVertexArrays(1,&vao_);
    if(program_)glDeleteProgram(program_);
    indexBuffer_=vertexBuffer_=vao_=program_=0;
    mvpLocation_=tintLocation_=textureLocation_=useTextureLocation_=-1;
    indexCount_=0;ranges_.clear();
}
} // namespace florida::render
