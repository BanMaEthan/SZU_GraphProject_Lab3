#include "TriMesh.h"

static const glm::vec3 basic_colors[8] = {
    glm::vec3(1.0, 1.0, 1.0),
    glm::vec3(1.0, 1.0, 0.0),
    glm::vec3(0.0, 1.0, 0.0),
    glm::vec3(0.0, 1.0, 1.0),
    glm::vec3(1.0, 0.0, 1.0),
    glm::vec3(1.0, 0.0, 0.0),
    glm::vec3(0.0, 0.0, 0.0),
    glm::vec3(0.0, 0.0, 1.0)
};

static const glm::vec3 cube_vertices[8] = {
    glm::vec3(-0.5, -0.5, -0.5),
    glm::vec3(0.5, -0.5, -0.5),
    glm::vec3(-0.5,  0.5, -0.5),
    glm::vec3(0.5,  0.5, -0.5),
    glm::vec3(-0.5, -0.5,  0.5),
    glm::vec3(0.5, -0.5,  0.5),
    glm::vec3(-0.5,  0.5,  0.5),
    glm::vec3(0.5,  0.5,  0.5)
};

static const glm::vec3 triangle_vertices[3] = {
    glm::vec3(-0.5, -0.5, 0.0),
    glm::vec3(0.5, -0.5, 0.0),
    glm::vec3(0.0, 0.5, 0.0)
};

static const glm::vec3 square_vertices[4] = {
    glm::vec3(-0.5, -0.5, 0.0),
    glm::vec3(0.5, -0.5, 0.0),
    glm::vec3(0.5, 0.5, 0.0),
    glm::vec3(-0.5, 0.5, 0.0)
};

TriMesh::TriMesh()
{
    scale = glm::vec3(1.0);
    rotation = glm::vec3(0.0);
    translation = glm::vec3(0.0);
}

TriMesh::~TriMesh() {}

std::vector<glm::vec3> TriMesh::getVertexPositions() { return vertex_positions; }
std::vector<glm::vec3> TriMesh::getVertexColors() { return vertex_colors; }
std::vector<glm::vec3> TriMesh::getVertexNormals() { return vertex_normals; }
std::vector<vec3i> TriMesh::getFaces() { return faces; }
std::vector<glm::vec3> TriMesh::getPoints() { return points; }
std::vector<glm::vec3> TriMesh::getColors() { return colors; }
std::vector<glm::vec3> TriMesh::getNormals() { return normals; }

void TriMesh::computeTriangleNormals()
{
    face_normals.resize(faces.size());
    for (size_t i = 0; i < faces.size(); i++) {
        auto& face = faces[i];
        glm::vec3 p0 = vertex_positions[face.x];
        glm::vec3 p1 = vertex_positions[face.y];
        glm::vec3 p2 = vertex_positions[face.z];
        glm::vec3 v01 = p1 - p0;
        glm::vec3 v02 = p2 - p0;
        face_normals[i] = glm::normalize(glm::cross(v01, v02));
    }
}

void TriMesh::computeVertexNormals()
{
    if (face_normals.size() == 0 && faces.size() > 0) {
        computeTriangleNormals();
    }
    vertex_normals.resize(vertex_positions.size(), glm::vec3(0, 0, 0));
    for (size_t i = 0; i < faces.size(); i++) {
        auto& face = faces[i];
        vertex_normals[face.x] += face_normals[i];
        vertex_normals[face.y] += face_normals[i];
        vertex_normals[face.z] += face_normals[i];
    }
    for (size_t i = 0; i < vertex_normals.size(); i++) {
        vertex_normals[i] = glm::normalize(vertex_normals[i]);
    }
}

glm::vec3 TriMesh::getTranslation() { return translation; }
glm::vec3 TriMesh::getRotation() { return rotation; }
glm::vec3 TriMesh::getScale() { return scale; }

glm::mat4 TriMesh::getModelMatrix()
{
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, getTranslation());
    model = glm::rotate(model, glm::radians(getRotation()[2]), glm::vec3(0.0, 0.0, 1.0));
    model = glm::rotate(model, glm::radians(getRotation()[1]), glm::vec3(0.0, 1.0, 0.0));
    model = glm::rotate(model, glm::radians(getRotation()[0]), glm::vec3(1.0, 0.0, 0.0));
    model = glm::scale(model, getScale());
    return model;
}

void TriMesh::setTranslation(glm::vec3 t) { translation = t; }
void TriMesh::setRotation(glm::vec3 r) { rotation = r; }
void TriMesh::setScale(glm::vec3 s) { scale = s; }

glm::vec4 TriMesh::getAmbient() { return ambient; }
glm::vec4 TriMesh::getDiffuse() { return diffuse; }
glm::vec4 TriMesh::getSpecular() { return specular; }
float TriMesh::getShininess() { return shininess; }

void TriMesh::setAmbient(glm::vec4 a) { ambient = a; }
void TriMesh::setDiffuse(glm::vec4 d) { diffuse = d; }
void TriMesh::setSpecular(glm::vec4 s) { specular = s; }
void TriMesh::setShininess(float sh) { shininess = sh; }

void TriMesh::cleanData()
{
    vertex_positions.clear();
    vertex_colors.clear();
    vertex_normals.clear();
    faces.clear();
    face_normals.clear();
    points.clear();
    colors.clear();
    normals.clear();
}

void TriMesh::storeFacesPoints()
{
    if (vertex_normals.size() == 0)
        computeVertexNormals();
    for (int i = 0; i < (int)faces.size(); i++)
    {
        points.push_back(vertex_positions[faces[i].x]);
        points.push_back(vertex_positions[faces[i].y]);
        points.push_back(vertex_positions[faces[i].z]);
        colors.push_back(vertex_colors[faces[i].x]);
        colors.push_back(vertex_colors[faces[i].y]);
        colors.push_back(vertex_colors[faces[i].z]);
        if (vertex_normals.size() != 0) {
            normals.push_back(vertex_normals[faces[i].x]);
            normals.push_back(vertex_normals[faces[i].y]);
            normals.push_back(vertex_normals[faces[i].z]);
        }
    }
}

void TriMesh::generateCube()
{
    cleanData();
    for (int i = 0; i < 8; i++) {
        vertex_positions.push_back(cube_vertices[i]);
        vertex_colors.push_back(basic_colors[i]);
    }
    faces.push_back(vec3i(0, 3, 1));
    faces.push_back(vec3i(0, 2, 3));
    faces.push_back(vec3i(1, 5, 4));
    faces.push_back(vec3i(1, 4, 0));
    faces.push_back(vec3i(4, 2, 0));
    faces.push_back(vec3i(4, 6, 2));
    faces.push_back(vec3i(5, 6, 4));
    faces.push_back(vec3i(5, 7, 6));
    faces.push_back(vec3i(2, 6, 7));
    faces.push_back(vec3i(2, 7, 3));
    faces.push_back(vec3i(1, 7, 5));
    faces.push_back(vec3i(1, 3, 7));
    storeFacesPoints();
}

void TriMesh::generateTriangle(glm::vec3 color)
{
    cleanData();
    for (int i = 0; i < 3; i++) {
        vertex_positions.push_back(triangle_vertices[i]);
        vertex_colors.push_back(color);
    }
    faces.push_back(vec3i(0, 1, 2));
    storeFacesPoints();
}

void TriMesh::generateSquare(glm::vec3 color)
{
    cleanData();
    for (int i = 0; i < 4; i++) {
        vertex_positions.push_back(square_vertices[i]);
        vertex_colors.push_back(color);
    }
    faces.push_back(vec3i(0, 1, 2));
    faces.push_back(vec3i(0, 2, 3));
    storeFacesPoints();
}

void TriMesh::readOff(const std::string& filename)
{
    if (filename.empty()) return;
    std::ifstream fin;
    fin.open(filename);
    if (!fin) return;
    cleanData();
    int nVertices, nFaces, nEdges;
    std::string str;
    fin >> str;
    fin >> nVertices >> nFaces >> nEdges;
    for (int i = 0; i < nVertices; i++) {
        glm::vec3 tmp_node;
        fin >> tmp_node.x >> tmp_node.y >> tmp_node.z;
        vertex_positions.push_back(tmp_node);
        vertex_colors.push_back(tmp_node);
    }
    for (int i = 0; i < nFaces; i++) {
        int num, a, b, c;
        fin >> num >> a >> b >> c;
        faces.push_back(vec3i(a, b, c));
    }
    fin.close();
    storeFacesPoints();
} 

void TriMesh::fitBottomToY0()
{
    if (vertex_positions.empty()) return;
    float minY = vertex_positions[0].y;
    for (auto &p : vertex_positions) minY = std::min(minY, p.y);
    translation.y = translation.y - minY;
}

glm::mat4 Light::getShadowProjectionMatrix()
{
    glm::vec4 L = glm::vec4(this->getTranslation(), 1.0f);
    float lx = L.x, ly = L.y, lz = L.z;
    glm::mat4 S(1.0f);
    S[0][0] = ly;   S[0][1] = 0.0f; S[0][2] = 0.0f;  S[0][3] = 0.0f;
    S[1][0] = -lx;  S[1][1] = 0.0f; S[1][2] = -lz;  S[1][3] = -1.0f;
    S[2][0] = 0.0f; S[2][1] = 0.0f; S[2][2] = ly;    S[2][3] = 0.0f;
    S[3][0] = 0.0f; S[3][1] = 0.0f; S[3][2] = 0.0f;  S[3][3] = ly;
    return S;
}

glm::mat4 Light::getShadowProjectionMatrixForPlane(const glm::vec4& plane)
{
    glm::vec4 P = plane;
    // ensure plane normal normalized to avoid scaling artifacts
    glm::vec3 n = glm::normalize(glm::vec3(P));
    P = glm::vec4(n, P.w);
    glm::vec4 L = glm::vec4(this->getTranslation(), 1.0f);
    float dotPL = glm::dot(P, L);
    glm::mat4 S = dotPL * glm::mat4(1.0f) - glm::outerProduct(L, P);
    return S;
}