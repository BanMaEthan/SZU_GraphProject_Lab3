#include "Angel.h"
#include "TriMesh.h"
#include "Camera.h"

#include <vector>
#include <string>
#include <algorithm>
//Vison2

//Vison 10
int WIDTH = 600;
int HEIGHT = 600;
bool g_isOrtho = false;
float lightStep = 0.1f;

struct GLObject
{
    GLuint vao;
    GLuint vbo;
    GLuint program;
    std::string vshader;
    std::string fshader;
    GLuint pLocation;
    GLuint cLocation;
    GLuint nLocation;
    GLuint modelLocation;
    GLuint viewLocation;
    GLuint projectionLocation;
    GLuint shadowLocation;
    GLuint ambientOpen;
    GLuint DiffuseOpen;
    GLuint SpecularOpen;
    GLuint enableClipLocation;
    GLuint clipPlaneLocation;
    GLuint objectModelMatrixLocation;
};

GLObject meshObj;
GLObject groundObj;
GLObject wallObj;
Light *light = new Light();
TriMesh *mesh = new TriMesh();
TriMesh *ground = new TriMesh();
TriMesh *wall = new TriMesh();
Camera *camera = new Camera();

void bindObject(TriMesh *m, GLObject &obj, const std::string &vshader, const std::string &fshader)
{
    glGenVertexArrays(1, &obj.vao);
    glBindVertexArray(obj.vao);

    glGenBuffers(1, &obj.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, obj.vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 (m->getPoints().size() + m->getColors().size() + m->getNormals().size()) * sizeof(glm::vec3),
                 NULL,
                 GL_STATIC_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, m->getPoints().size() * sizeof(glm::vec3), &m->getPoints()[0]);
    glBufferSubData(GL_ARRAY_BUFFER, m->getPoints().size() * sizeof(glm::vec3), m->getColors().size() * sizeof(glm::vec3), &m->getColors()[0]);
    glBufferSubData(GL_ARRAY_BUFFER, (m->getPoints().size() + m->getColors().size()) * sizeof(glm::vec3), m->getNormals().size() * sizeof(glm::vec3), &m->getNormals()[0]);

    obj.vshader = vshader;
    obj.fshader = fshader;
    obj.program = InitShader(obj.vshader.c_str(), obj.fshader.c_str());

    obj.pLocation = glGetAttribLocation(obj.program, "vPosition");
    glEnableVertexAttribArray(obj.pLocation);
    glVertexAttribPointer(obj.pLocation, 3, GL_FLOAT, GL_FALSE, 0, BUFFER_OFFSET(0));

    obj.cLocation = glGetAttribLocation(obj.program, "vColor");
    glEnableVertexAttribArray(obj.cLocation);
    glVertexAttribPointer(obj.cLocation, 3, GL_FLOAT, GL_FALSE, 0, BUFFER_OFFSET(m->getPoints().size() * sizeof(glm::vec3)));

    obj.nLocation = glGetAttribLocation(obj.program, "vNormal");
    glEnableVertexAttribArray(obj.nLocation);
    glVertexAttribPointer(obj.nLocation, 3, GL_FLOAT, GL_FALSE, 0, BUFFER_OFFSET((m->getPoints().size() + m->getColors().size()) * sizeof(glm::vec3)));

    obj.modelLocation = glGetUniformLocation(obj.program, "model");
    obj.viewLocation = glGetUniformLocation(obj.program, "view");
    obj.projectionLocation = glGetUniformLocation(obj.program, "projection");
    obj.shadowLocation = glGetUniformLocation(obj.program, "isShadow");
    obj.ambientOpen = glGetUniformLocation(obj.program, "ambientOpen");
    obj.DiffuseOpen = glGetUniformLocation(obj.program, "DiffuseOpen");
    obj.SpecularOpen = glGetUniformLocation(obj.program, "SpecularOpen");
    obj.enableClipLocation = glGetUniformLocation(obj.program, "enableClip");
    obj.clipPlaneLocation = glGetUniformLocation(obj.program, "clipPlane");
    obj.objectModelMatrixLocation = glGetUniformLocation(obj.program, "objectModelMatrix");
}

void bindLightAndMaterial(TriMesh *m, GLObject &obj, Light *lt, Camera *cam)
{
    glUniform3fv(glGetUniformLocation(obj.program, "eye_position"), 1, &cam->eye[0]);

    glm::vec4 meshAmbient = m->getAmbient();
    glm::vec4 meshDiffuse = m->getDiffuse();
    glm::vec4 meshSpecular = m->getSpecular();
    float meshShininess = m->getShininess();
    glUniform4fv(glGetUniformLocation(obj.program, "material.ambient"), 1, &meshAmbient[0]);
    glUniform4fv(glGetUniformLocation(obj.program, "material.diffuse"), 1, &meshDiffuse[0]);
    glUniform4fv(glGetUniformLocation(obj.program, "material.specular"), 1, &meshSpecular[0]);
    glUniform1f(glGetUniformLocation(obj.program, "material.shininess"), meshShininess);

    glm::vec4 lightAmbient = lt->getAmbient();
    glm::vec4 lightDiffuse = lt->getDiffuse();
    glm::vec4 lightSpecular = lt->getSpecular();
    glm::vec3 lightPosition = lt->getTranslation();
    glUniform4fv(glGetUniformLocation(obj.program, "light.ambient"), 1, &lightAmbient[0]);
    glUniform4fv(glGetUniformLocation(obj.program, "light.diffuse"), 1, &lightDiffuse[0]);
    glUniform4fv(glGetUniformLocation(obj.program, "light.specular"), 1, &lightSpecular[0]);
    glUniform3fv(glGetUniformLocation(obj.program, "light.position"), 1, &lightPosition[0]);
}

void mouse_button_callback(GLFWwindow *window, int button, int action, int mods)
{
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
    {
        double x, y;
        glfwGetCursorPos(window, &x, &y);
        float half_winx = WIDTH / 2.0;
        float half_winy = HEIGHT / 2.0;
        float lx = float(x - half_winx) / half_winx;
        float ly = float(HEIGHT - y - half_winy) / half_winy;
        glm::vec3 pos = light->getTranslation();
        pos.x = lx;
        pos.y = std::max(ly, 0.2f);
        light->setTranslation(pos);
    }
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
    glViewport(0, 0, width, height);
}

void init()
{
    std::string vshader = "shaders/vshader.glsl";
    std::string fshader = "shaders/fshader.glsl";

    light->setTranslation(glm::vec3(0.5, 1.5, 1.5));
    light->setAmbient(glm::vec4(1.0, 1.0, 1.0, 1.0));
    light->setDiffuse(glm::vec4(1.0, 1.0, 1.0, 1.0));
    light->setSpecular(glm::vec4(1.0, 1.0, 1.0, 1.0));

    mesh->setTranslation(glm::vec3(0.0, 0.5, 0.0));
    mesh->setRotation(glm::vec3(0.0, 0.0, 0.0));
    mesh->setScale(glm::vec3(1.0, 1.0, 1.0));
    mesh->setAmbient(glm::vec4(0.2, 0.2, 0.2, 1.0));
    mesh->setDiffuse(glm::vec4(0.7, 0.7, 0.7, 1.0));
    mesh->setSpecular(glm::vec4(0.2, 0.2, 0.2, 1.0));
    mesh->setShininess(1.0);

    bindObject(mesh, meshObj, vshader, fshader);

    ground->generateSquare(glm::vec3(0.6, 0.6, 0.6));
    ground->setRotation(glm::vec3(90.0, 0.0, 0.0));
    ground->setTranslation(glm::vec3(0.0, 0.0, 0.0));
    ground->setScale(glm::vec3(60.0, 60.0, 60.0));
    ground->setAmbient(glm::vec4(0.3, 0.3, 0.3, 1.0));
    ground->setDiffuse(glm::vec4(0.7, 0.7, 0.7, 1.0));
    ground->setSpecular(glm::vec4(0.05, 0.05, 0.05, 1.0));
    ground->setShininess(8.0);
    bindObject(ground, groundObj, vshader, fshader);
    glUseProgram(groundObj.program);
    glUniform1i(groundObj.ambientOpen, 1);
    glUniform1i(groundObj.DiffuseOpen, 1);
    glUniform1i(groundObj.SpecularOpen, 1);

    wall->generateSquare(glm::vec3(0.6, 0.6, 0.6));
    wall->setRotation(glm::vec3(0.0, 0.0, 0.0));
    wall->setTranslation(glm::vec3(0.0, 0.0, -15.0));
    wall->setScale(glm::vec3(60.0, 60.0, 60.0));
    wall->setAmbient(glm::vec4(0.3, 0.3, 0.3, 1.0));
    wall->setDiffuse(glm::vec4(0.7, 0.7, 0.7, 1.0));
    wall->setSpecular(glm::vec4(0.05, 0.05, 0.05, 1.0));
    wall->setShininess(8.0);
    bindObject(wall, wallObj, vshader, fshader);
    glUseProgram(wallObj.program);
    glUniform1i(wallObj.ambientOpen, 1);
    glUniform1i(wallObj.DiffuseOpen, 1);
    glUniform1i(wallObj.SpecularOpen, 1);
    glClearColor(0.5, 0.5, 0.5, 1.0);
    glViewport(0, 0, WIDTH, HEIGHT);
    glUseProgram(meshObj.program);
    glUniform1i(meshObj.ambientOpen, 1);
    glUniform1i(meshObj.DiffuseOpen, 1);
    glUniform1i(meshObj.SpecularOpen, 1);
}

void drawMeshWithShadow()
{
    camera->updateCamera();
    camera->viewMatrix = camera->getViewMatrix();
    camera->projMatrix = camera->getProjectionMatrix(g_isOrtho);

    // 1. Draw ground and set stencil to 1
    glBindVertexArray(groundObj.vao);
    glUseProgram(groundObj.program);
    glm::mat4 groundModel = ground->getModelMatrix();
    glUniformMatrix4fv(groundObj.modelLocation, 1, GL_FALSE, &groundModel[0][0]);
    glUniformMatrix4fv(groundObj.viewLocation, 1, GL_FALSE, &camera->viewMatrix[0][0]);
    glUniformMatrix4fv(groundObj.projectionLocation, 1, GL_FALSE, &camera->projMatrix[0][0]);
    glUniform1i(groundObj.shadowLocation, 0);
    bindLightAndMaterial(ground, groundObj, light, camera);
    glStencilMask(0xFF);
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glDrawArrays(GL_TRIANGLES, 0, ground->getPoints().size());

    // 2. Draw wall and set stencil to 2
    glBindVertexArray(wallObj.vao);
    glUseProgram(wallObj.program);
    glm::mat4 wallModel = wall->getModelMatrix();
    glUniformMatrix4fv(wallObj.modelLocation, 1, GL_FALSE, &wallModel[0][0]);
    glUniformMatrix4fv(wallObj.viewLocation, 1, GL_FALSE, &camera->viewMatrix[0][0]);
    glUniformMatrix4fv(wallObj.projectionLocation, 1, GL_FALSE, &camera->projMatrix[0][0]);
    glUniform1i(wallObj.shadowLocation, 0);
    bindLightAndMaterial(wall, wallObj, light, camera);
    glStencilFunc(GL_ALWAYS, 2, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glDrawArrays(GL_TRIANGLES, 0, wall->getPoints().size());

    // 3. Draw the mesh itself
    glBindVertexArray(meshObj.vao);
    glUseProgram(meshObj.program);
    glm::mat4 modelMatrix = mesh->getModelMatrix();
    glUniformMatrix4fv(meshObj.modelLocation, 1, GL_FALSE, &modelMatrix[0][0]);
    glUniformMatrix4fv(meshObj.viewLocation, 1, GL_FALSE, &camera->viewMatrix[0][0]);
    glUniformMatrix4fv(meshObj.projectionLocation, 1, GL_FALSE, &camera->projMatrix[0][0]);
    glUniform1i(meshObj.shadowLocation, 0);
    glStencilMask(0x00);
    bindLightAndMaterial(mesh, meshObj, light, camera);
    glDrawArrays(GL_TRIANGLES, 0, mesh->getPoints().size());

    // 4. Draw shadows
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-1.0f, -1.0f);
    glDepthMask(GL_FALSE);

    // 4a. Draw ground shadow
    glUniform1i(meshObj.enableClipLocation, 1);
    glUniform4fv(meshObj.clipPlaneLocation, 1, &glm::vec4(0, 1, 0, 0)[0]);
    glUniformMatrix4fv(meshObj.objectModelMatrixLocation, 1, GL_FALSE, &mesh->getModelMatrix()[0][0]);

    glm::mat4 shadowMat = light->getShadowProjectionMatrix();
    glm::mat4 shadowModel = shadowMat * mesh->getModelMatrix();
    glUniformMatrix4fv(meshObj.modelLocation, 1, GL_FALSE, &shadowModel[0][0]);
    glUniformMatrix4fv(meshObj.viewLocation, 1, GL_FALSE, &camera->viewMatrix[0][0]);
    glUniformMatrix4fv(meshObj.projectionLocation, 1, GL_FALSE, &camera->projMatrix[0][0]);
    glUniform1i(meshObj.shadowLocation, 1);
    glStencilFunc(GL_EQUAL, 1, 0xFF);
    glStencilMask(0x00);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    glDrawArrays(GL_TRIANGLES, 0, mesh->getPoints().size());

    glUniform1i(meshObj.enableClipLocation, 0);

    // 4b. Draw wall shadow
    glm::vec3 nWall = glm::vec3(glm::rotate(glm::mat4(1.0f), glm::radians(wall->getRotation().y), glm::vec3(0,1,0)) * glm::vec4(0,0,1,0));
    nWall = glm::normalize(nWall);
    glm::vec4 wallPlane = glm::vec4(nWall, -glm::dot(nWall, wall->getTranslation()));
    glm::mat4 shadowWall = light->getShadowProjectionMatrixForPlane(wallPlane) * mesh->getModelMatrix();
    glUniformMatrix4fv(meshObj.modelLocation, 1, GL_FALSE, &shadowWall[0][0]);
    glUniformMatrix4fv(meshObj.viewLocation, 1, GL_FALSE, &camera->viewMatrix[0][0]);
    glUniformMatrix4fv(meshObj.projectionLocation, 1, GL_FALSE, &camera->projMatrix[0][0]);
    glUniform1i(meshObj.shadowLocation, 1);
    glStencilFunc(GL_EQUAL, 2, 0xFF);
    glDrawArrays(GL_TRIANGLES, 0, mesh->getPoints().size());

    // 5. Cleanup
    glDepthMask(GL_TRUE);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glStencilFunc(GL_ALWAYS, 0, 0xFF);
    glStencilMask(0xFF);
}

void printHelp()
{
    std::cout << "================================================" << std::endl;
    std::cout << "Mouse: left click to move light on screen" << std::endl;
    std::cout << "Light: Arrow keys X/Y, PageUp/PageDown Z" << std::endl;
    std::cout << "Camera: 2/3 left/right, 8/5 up/down, 1/7 forward/back" << std::endl;
    std::cout << "Wall: R/F forward/back, T/G yaw +-45 deg" << std::endl;
    std::cout << "q/a/w/s: load sphere/Pikachu/Squirtle/sphere_coarse" << std::endl;
    std::cout << "SPACE,u/U,i/I,o/O: camera reset/rotate/up/radius" << std::endl;
    std::cout << "================================================" << std::endl;
}

void key_callback(GLFWwindow *window, int key, int scancode, int action, int mods)
{
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GL_TRUE);
    } else if (key == GLFW_KEY_H && action == GLFW_PRESS) {
        printHelp();
    } else if ((key == GLFW_KEY_LEFT) && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
        glm::vec3 p = light->getTranslation(); p.x -= lightStep; light->setTranslation(p);
    } else if ((key == GLFW_KEY_RIGHT) && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
        glm::vec3 p = light->getTranslation(); p.x += lightStep; light->setTranslation(p);
    } else if ((key == GLFW_KEY_UP) && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
        glm::vec3 p = light->getTranslation(); p.y = std::max(p.y + lightStep, 0.2f); light->setTranslation(p);
    } else if ((key == GLFW_KEY_DOWN) && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
        glm::vec3 p = light->getTranslation(); p.y = std::max(p.y - lightStep, 0.2f); light->setTranslation(p);
    } else if ((key == GLFW_KEY_PAGE_UP) && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
        glm::vec3 p = light->getTranslation(); p.z -= lightStep; light->setTranslation(p);
    } else if ((key == GLFW_KEY_PAGE_DOWN) && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
        glm::vec3 p = light->getTranslation(); p.z += lightStep; light->setTranslation(p);
    } else if ((key == GLFW_KEY_2) && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
        camera->translate(glm::vec3(-0.3f, 0.0f, 0.0f));
    } else if ((key == GLFW_KEY_3) && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
        camera->translate(glm::vec3(0.3f, 0.0f, 0.0f));
    } else if ((key == GLFW_KEY_8) && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
        camera->translate(glm::vec3(0.0f, 0.3f, 0.0f));
    } else if ((key == GLFW_KEY_5) && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
        camera->translate(glm::vec3(0.0f, -0.3f, 0.0f));
    } else if ((key == GLFW_KEY_1) && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
        camera->translate(glm::vec3(0.0f, 0.0f, 0.3f));
    } else if ((key == GLFW_KEY_7) && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
        camera->translate(glm::vec3(0.0f, 0.0f, -0.3f));
    } else if ((key == GLFW_KEY_M) && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
        glm::vec3 t = mesh->getTranslation(); t.y += 0.05f; mesh->setTranslation(t);
    } else if ((key == GLFW_KEY_N) && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
        glm::vec3 t = mesh->getTranslation(); t.y = std::max(0.0f, t.y - 0.05f); mesh->setTranslation(t);
    } else if (key == GLFW_KEY_Q && action == GLFW_PRESS) {
        mesh = new TriMesh();
        mesh->readOff("./assets/sphere.off");
        mesh->fitBottomToY0();
        mesh->setTranslation(glm::vec3(0.0, 0.5, 0.0));
        mesh->setRotation(glm::vec3(0.0, 0.0, 0.0));
        mesh->setScale(glm::vec3(1.0, 1.0, 1.0));
        mesh->setAmbient(glm::vec4(0.2, 0.2, 0.2, 1.0));
        mesh->setDiffuse(glm::vec4(0.7, 0.7, 0.7, 1.0));
        mesh->setSpecular(glm::vec4(0.2, 0.2, 0.2, 1.0));
        mesh->setShininess(16.0);
        bindObject(mesh, meshObj, "shaders/vshader.glsl", "shaders/fshader.glsl");
        glUseProgram(meshObj.program);
        glUniform1i(meshObj.ambientOpen, 1);
        glUniform1i(meshObj.DiffuseOpen, 1);
        glUniform1i(meshObj.SpecularOpen, 1);
    } else if (key == GLFW_KEY_A && action == GLFW_PRESS) {
        mesh = new TriMesh();
        mesh->readOff("./assets/Pikachu.off");
        mesh->fitBottomToY0();
        mesh->setTranslation(glm::vec3(0.0, 0.5, 0.0));
        mesh->setRotation(glm::vec3(0.0, 0.0, 0.0));
        mesh->setScale(glm::vec3(1.0, 1.0, 1.0));
        mesh->setAmbient(glm::vec4(0.2, 0.2, 0.2, 1.0));
        mesh->setDiffuse(glm::vec4(0.7, 0.7, 0.7, 1.0));
        mesh->setSpecular(glm::vec4(0.2, 0.2, 0.2, 1.0));
        mesh->setShininess(16.0);
        bindObject(mesh, meshObj, "shaders/vshader.glsl", "shaders/fshader.glsl");
        glUseProgram(meshObj.program);
        glUniform1i(meshObj.ambientOpen, 1);
        glUniform1i(meshObj.DiffuseOpen, 1);
        glUniform1i(meshObj.SpecularOpen, 1);
    } else if (key == GLFW_KEY_W && action == GLFW_PRESS) {
        mesh = new TriMesh();
        mesh->readOff("./assets/Squirtle.off");
        mesh->fitBottomToY0();
        mesh->setTranslation(glm::vec3(0.0, 0.5, 0.0));
        mesh->setRotation(glm::vec3(0.0, 0.0, 0.0));
        mesh->setScale(glm::vec3(1.0, 1.0, 1.0));
        mesh->setAmbient(glm::vec4(0.2, 0.2, 0.2, 1.0));
        mesh->setDiffuse(glm::vec4(0.7, 0.7, 0.7, 1.0));
        mesh->setSpecular(glm::vec4(0.2, 0.2, 0.2, 1.0));
        mesh->setShininess(16.0);
        bindObject(mesh, meshObj, "shaders/vshader.glsl", "shaders/fshader.glsl");
        glUseProgram(meshObj.program);
        glUniform1i(meshObj.ambientOpen, 1);
        glUniform1i(meshObj.DiffuseOpen, 1);
        glUniform1i(meshObj.SpecularOpen, 1);
    } else if (key == GLFW_KEY_S && action == GLFW_PRESS) {
        mesh = new TriMesh();
        mesh->readOff("./assets/sphere_coarse.off");
        mesh->fitBottomToY0();
        mesh->setTranslation(glm::vec3(0.0, 0.5, 0.0));
        mesh->setRotation(glm::vec3(0.0, 0.0, 0.0));
        mesh->setScale(glm::vec3(1.0, 1.0, 1.0));
        mesh->setAmbient(glm::vec4(0.2, 0.2, 0.2, 1.0));
        mesh->setDiffuse(glm::vec4(0.7, 0.7, 0.7, 1.0));
        mesh->setSpecular(glm::vec4(0.2, 0.2, 0.2, 1.0));
        mesh->setShininess(16.0);
        bindObject(mesh, meshObj, "shaders/vshader.glsl", "shaders/fshader.glsl");
        glUseProgram(meshObj.program);
        glUniform1i(meshObj.ambientOpen, 1);
        glUniform1i(meshObj.DiffuseOpen, 1);
        glUniform1i(meshObj.SpecularOpen, 1);
    } else if ((key == GLFW_KEY_R) && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
        glm::vec3 tr = wall->getTranslation(); tr.z += 0.3f; wall->setTranslation(tr);
    } else if ((key == GLFW_KEY_F) && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
        glm::vec3 tr = wall->getTranslation(); tr.z -= 0.3f; wall->setTranslation(tr);
    } else if ((key == GLFW_KEY_T) && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
        glm::vec3 rot = wall->getRotation(); rot.y = std::min(rot.y + 2.0f, 45.0f); wall->setRotation(rot);
    } else if ((key == GLFW_KEY_G) && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
        glm::vec3 rot = wall->getRotation(); rot.y = std::max(rot.y - 2.0f, -45.0f); wall->setRotation(rot);
    } else if (key == GLFW_KEY_P && action == GLFW_PRESS) {
        g_isOrtho = !g_isOrtho;
    } else {
        camera->keyboard(key, action, mods);
    }
}

int main(int argc, char **argv)
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    glfwWindowHint(GLFW_STENCIL_BITS, 8);

    GLFWwindow *window = glfwCreateWindow(WIDTH, HEIGHT, "Lab3_final", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window!" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, key_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK)
    {
        std::cout << "Failed to initialize GLEW" << std::endl;
        return -1;
    }
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_STENCIL_TEST);
    glEnable(GL_CLIP_DISTANCE0);
    glClearStencil(0);

    mesh->readOff("./assets/sphere.off");
    init();
    printHelp();

    while (!glfwWindowShouldClose(window))
    {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
        drawMeshWithShadow();
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}