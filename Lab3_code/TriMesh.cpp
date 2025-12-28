// ==========================================================================================
//                                     TriMesh.cpp
//  Author:
//  Description: This file implements the TriMesh class, which provides functionalities for
//               creating, manipulating, and rendering 3D triangular meshes. It includes
//               methods for generating basic geometric shapes (cube, triangle, square),
//               loading models from .off files, computing vertex and face normals, and
//               managing model transformations (translation, rotation, scale).
//
//               It also implements the Light class, which is a subclass of TriMesh, used
//               to represent a light source in the scene. The Light class provides methods
//               to calculate the shadow projection matrix onto a plane (specifically y=0
//               or a general plane), which is essential for rendering shadows.
// ==========================================================================================

#include "TriMesh.h"

// Basic color table: provides sample colors for the vertices of a cube.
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

// The 8 vertices of a cube (edge length 1, centered at the origin).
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

// The vertices of a triangle (unit size, centered at the origin).
static const glm::vec3 triangle_vertices[3] = {
    glm::vec3(-0.5, -0.5, 0.0),
    glm::vec3(0.5, -0.5, 0.0),
    glm::vec3(0.0, 0.5, 0.0)
};

// The vertices of a square (unit size, on the z=0 plane).
static const glm::vec3 square_vertices[4] = {
    glm::vec3(-0.5, -0.5, 0.0),
    glm::vec3(0.5, -0.5, 0.0),
    glm::vec3(0.5, 0.5, 0.0),
    glm::vec3(-0.5, 0.5, 0.0)
};

/**
 * @brief Constructor for TriMesh.
 *        Initializes the geometric transformations (scale, rotation, translation) to default values.
 */
TriMesh::TriMesh()
{
    scale = glm::vec3(1.0);
    rotation = glm::vec3(0.0);
    translation = glm::vec3(0.0);
}

/**
 * @brief Destructor for TriMesh.
 */
TriMesh::~TriMesh() {}

// Accessor methods for vertex, color, normal, and face data.
std::vector<glm::vec3> TriMesh::getVertexPositions() { return vertex_positions; }
std::vector<glm::vec3> TriMesh::getVertexColors() { return vertex_colors; }
std::vector<glm::vec3> TriMesh::getVertexNormals() { return vertex_normals; }
std::vector<vec3i> TriMesh::getFaces() { return faces; }
// Accessor methods for expanded rendering data.
std::vector<glm::vec3> TriMesh::getPoints() { return points; }
std::vector<glm::vec3> TriMesh::getColors() { return colors; }
std::vector<glm::vec3> TriMesh::getNormals() { return normals; }

/**
 * @brief Computes the normal for each triangle face.
 *        The normal is calculated using the cross product of two edges of the triangle
 *        and then normalized.
 */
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

/**
 * @brief Computes the normal for each vertex.
 *        The vertex normal is calculated as the weighted average (here, equal weights)
 *        of the normals of the adjacent faces, and then normalized.
 */
void TriMesh::computeVertexNormals()
{
    // If face normals have not been computed, compute them first.
    if (face_normals.size() == 0 && faces.size() > 0) {
        computeTriangleNormals();
    }
    // Initialize vertex normals to zero.
    vertex_normals.resize(vertex_positions.size(), glm::vec3(0, 0, 0));
    // Accumulate face normals for each vertex.
    for (size_t i = 0; i < faces.size(); i++) {
        auto& face = faces[i];
        vertex_normals[face.x] += face_normals[i];
        vertex_normals[face.y] += face_normals[i];
        vertex_normals[face.z] += face_normals[i];
    }
    // Normalize each vertex normal.
    for (size_t i = 0; i < vertex_normals.size(); i++) {
        vertex_normals[i] = glm::normalize(vertex_normals[i]);
    }
}

// Accessor methods for transformation properties.
glm::vec3 TriMesh::getTranslation() { return translation; }
glm::vec3 TriMesh::getRotation() { return rotation; }
glm::vec3 TriMesh::getScale() { return scale; }

/**
 * @brief Computes and returns the model matrix.
 *        The matrix is composed in the order: Translate * RotateZ * RotateY * RotateX * Scale.
 *        This order is consistent with the shader's matrix multiplication.
 * @return The 4x4 model matrix.
 */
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

// Setter methods for transformation properties.
void TriMesh::setTranslation(glm::vec3 t) { translation = t; }
void TriMesh::setRotation(glm::vec3 r) { rotation = r; }
void TriMesh::setScale(glm::vec3 s) { scale = s; }

// Accessor methods for material properties.
glm::vec4 TriMesh::getAmbient() { return ambient; }
glm::vec4 TriMesh::getDiffuse() { return diffuse; }
glm::vec4 TriMesh::getSpecular() { return specular; }
float TriMesh::getShininess() { return shininess; }

// Setter methods for material properties.
void TriMesh::setAmbient(glm::vec4 a) { ambient = a; }
void TriMesh::setDiffuse(glm::vec4 d) { diffuse = d; }
void TriMesh::setSpecular(glm::vec4 s) { specular = s; }
void TriMesh::setShininess(float sh) { shininess = sh; }

/**
 * @brief Clears all geometric and rendering data.
 *        Used before generating a new mesh or loading from a file.
 */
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

/**
 * @brief Expands the triangle faces into arrays of points, colors, and normals for rendering.
 *        Each face is converted into three vertices.
 */
void TriMesh::storeFacesPoints()
{
    // Compute vertex normals if they are not available.
    if (vertex_normals.size() == 0)
        computeVertexNormals();
    // For each face, store the vertex positions, colors, and normals.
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

/**
 * @brief Generates a cube mesh and expands it into a triangle list.
 */
void TriMesh::generateCube()
{
    cleanData();
    // Add vertices and colors.
    for (int i = 0; i < 8; i++) {
        vertex_positions.push_back(cube_vertices[i]);
        vertex_colors.push_back(basic_colors[i]);
    }
    // Define the 12 triangle faces of the cube.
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
    // Expand faces for rendering.
    storeFacesPoints();
}

/**
 * @brief Generates a single triangle mesh.
 * @param color The color of the triangle.
 */
void TriMesh::generateTriangle(glm::vec3 color)
{
    cleanData();
    // Add vertices and colors.
    for (int i = 0; i < 3; i++) {
        vertex_positions.push_back(triangle_vertices[i]);
        vertex_colors.push_back(color);
    }
    // Define the face.
    faces.push_back(vec3i(0, 1, 2));
    // Expand face for rendering.
    storeFacesPoints();
}

/**
 * @brief Generates a square mesh composed of two triangles.
 * @param color The color of the square.
 */
void TriMesh::generateSquare(glm::vec3 color)
{
    cleanData();
    // Add vertices and colors.
    for (int i = 0; i < 4; i++) {
        vertex_positions.push_back(square_vertices[i]);
        vertex_colors.push_back(color);
    }
    // Define the two triangle faces.
    faces.push_back(vec3i(0, 1, 2));
    faces.push_back(vec3i(0, 2, 3));
    // Expand faces for rendering.
    storeFacesPoints();
}

/**
 * @brief Reads a triangle mesh from an .off file.
 *        Loads vertices and faces, then expands them for rendering.
 * @param filename The path to the .off file.
 */
void TriMesh::readOff(const std::string& filename)
{
    if (filename.empty()) return;
    std::ifstream fin;
    fin.open(filename);
    if (!fin) return;
    cleanData();
    int nVertices, nFaces, nEdges;
    std::string str;
    // Read header.
    fin >> str; // "OFF"
    fin >> nVertices >> nFaces >> nEdges;
    // Read vertices.
    for (int i = 0; i < nVertices; i++) {
        glm::vec3 tmp_node;
        fin >> tmp_node.x >> tmp_node.y >> tmp_node.z;
        vertex_positions.push_back(tmp_node);
        vertex_colors.push_back(tmp_node); // Use vertex position as color for visualization.
    }
    // Read faces.
    for (int i = 0; i < nFaces; i++) {
        int num, a, b, c;
        fin >> num >> a >> b >> c; // num is the number of vertices per face (should be 3).
        faces.push_back(vec3i(a, b, c));
    }
    fin.close();
    // Expand faces for rendering.
    storeFacesPoints();
}

/**
 * @brief Aligns the bottom of the model to the y=0 plane.
 *        This is done by translating the model so that its lowest point is on the ground.
 */
void TriMesh::fitBottomToY0()
{
    if (vertex_positions.empty()) return;
    // Find the minimum y-coordinate.
    float minY = vertex_positions[0].y;
    for (auto &p : vertex_positions) minY = std::min(minY, p.y);
    // Translate the model upwards by -minY.
    translation.y = translation.y - minY;
}

/**
 * @brief Calculates the shadow projection matrix for a point light onto the y=0 ground plane.
 *        The matrix is derived based on the light's position.
 * @return The 4x4 shadow projection matrix.
 */
glm::mat4 Light::getShadowProjectionMatrix()
{
    glm::vec4 L = glm::vec4(this->getTranslation(), 1.0f);
    float lx = L.x, ly = L.y, lz = L.z;
    glm::mat4 S(1.0f);
    // This is a specific form of the shadow projection matrix for a plane y=0.
    S[0][0] = ly;   S[0][1] = 0.0f; S[0][2] = 0.0f;  S[0][3] = 0.0f;
    S[1][0] = -lx;  S[1][1] = 0.0f; S[1][2] = -lz;  S[1][3] = -1.0f;
    S[2][0] = 0.0f; S[2][1] = 0.0f; S[2][2] = ly;    S[2][3] = 0.0f;
    S[3][0] = 0.0f; S[3][1] = 0.0f; S[3][2] = 0.0f;  S[3][3] = ly;
    return S;
}

/**
 * @brief Calculates the shadow projection matrix for a point light onto an arbitrary plane.
 *        The formula is S = (P·L)I - L⊗P, where P is the plane equation and L is the light position.
 * @param plane The plane equation in the form (ax + by + cz + d = 0), represented as glm::vec4(a, b, c, d).
 * @return The 4x4 shadow projection matrix.
 */
glm::mat4 Light::getShadowProjectionMatrixForPlane(const glm::vec4& plane)
{
    glm::vec4 P = plane;
    // Ensure the plane normal is normalized to avoid scaling artifacts in the projection.
    glm::vec3 n = glm::normalize(glm::vec3(P));
    P = glm::vec4(n, P.w);
    // Light position as a homogeneous coordinate.
    glm::vec4 L = glm::vec4(this->getTranslation(), 1.0f);
    // Dot product of the plane and light position.
    float dotPL = glm::dot(P, L);
    // Calculate the shadow matrix using the outer product.
    glm::mat4 S = dotPL * glm::mat4(1.0f) - glm::outerProduct(L, P);
    return S;
}