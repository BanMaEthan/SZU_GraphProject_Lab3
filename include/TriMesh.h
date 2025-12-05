#ifndef _TRI_MESH_H_
#define _TRI_MESH_H_

#include "Angel.h"

#include <fstream>
#include <sstream>
#include <iostream>
#include <vector>
#include <string>

typedef struct vIndex {
    unsigned int x, y, z;
    vIndex(int ix, int iy, int iz) : x(ix), y(iy), z(iz) {}
} vec3i;

class TriMesh
{
public:
    TriMesh();
    ~TriMesh();

    std::vector<glm::vec3> getVertexPositions();
    std::vector<glm::vec3> getVertexColors();
    std::vector<glm::vec3> getVertexNormals();
    std::vector<vec3i> getFaces();
    std::vector<glm::vec3> getPoints();
    std::vector<glm::vec3> getColors();
    std::vector<glm::vec3> getNormals();

    void computeTriangleNormals();
    void computeVertexNormals();

    glm::vec3 getTranslation();
    glm::vec3 getRotation();
    glm::vec3 getScale();
    glm::mat4 getModelMatrix();

    void setTranslation(glm::vec3 translation);
    void setRotation(glm::vec3 rotation);
    void setScale(glm::vec3 scale);

    glm::vec4 getAmbient();
    glm::vec4 getDiffuse();
    glm::vec4 getSpecular();
    float getShininess();

    void setAmbient(glm::vec4 _ambient);
    void setDiffuse(glm::vec4 _diffuse);
    void setSpecular(glm::vec4 _specular);
    void setShininess(float shininess);

    void generateCube();
    void generateTriangle(glm::vec3 color);
    void generateSquare(glm::vec3 color);
    void readOff(const std::string& filename);

    void storeFacesPoints();
    void cleanData();

    void fitBottomToY0();

protected:
    std::vector<glm::vec3> vertex_positions;
    std::vector<glm::vec3> vertex_colors;
    std::vector<glm::vec3> vertex_normals;

    std::vector<vec3i> faces;
    std::vector<glm::vec3> face_normals;

    std::vector<glm::vec3> points;
    std::vector<glm::vec3> colors;
    std::vector<glm::vec3> normals;

    glm::vec3 translation;
    glm::vec3 rotation;
    glm::vec3 scale;

    glm::vec4 ambient;
    glm::vec4 diffuse;
    glm::vec4 specular;
    float shininess;
};

class Light : public TriMesh {
public:
    glm::mat4 getShadowProjectionMatrix();
    glm::mat4 getShadowProjectionMatrixForPlane(const glm::vec4& plane);
};

#endif