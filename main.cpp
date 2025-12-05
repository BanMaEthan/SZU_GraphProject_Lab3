//
// main.cpp
//
// 本文件是程序的主入口点，负责初始化OpenGL环境、加载3D模型、设置光照和相机，
// 并实现核心的软阴影渲染逻辑。主要功能和技术亮点包括：
// 1.  **窗口与上下文管理**：使用GLFW创建窗口和OpenGL上下文。
// 2.  **模型加载与渲染**：通过TriMesh类加载.off格式的3D模型，并进行渲染。
// 3.  **软阴影实现**：
//     -   **阴影投射**：使用一个投影矩阵将物体投射到地面和墙体上形成阴影。
//     -   **软化效果**：通过在光源周围生成多个采样点，多次渲染半透明的阴影并进行混合，来模拟软阴影效果。
// 4.  **模板缓冲应用**：使用模板缓冲来限制阴影只在地面和墙体上渲染，避免阴影“悬空”。
// 5.  **深度冲突（Z-fighting）处理**：利用`glPolygonOffset`来解决阴影平面和接收平面之间的深度冲突问题。
// 6.  **交互式控制**：支持通过键盘和鼠标来控制相机、光源和场景中的物体。
//
#include "Angel.h"//BanmaXM
#include "TriMesh.h"
#include "Camera.h"

#include <vector>
#include <string>
#include <algorithm>
#include <random>

// --- 全局变量 ---
int WIDTH = 600; // 窗口宽度
int HEIGHT = 600; // 窗口高度
bool g_isOrtho = false; // 切换投影模式（正交/透视）的标志
float lightStep = 0.1f; // 光源移动的步长

// 存储软阴影采样点的位置偏移和权重
std::vector<std::pair<glm::vec3, float>> shadowSamples;

// OpenGL绘制对象结构体
// 封装了渲染一个对象所需的所有OpenGL相关资源，
// 包括VAO, VBO, 着色器程序，以及各种属性和uniform变量的位置句柄。
struct GLObject
{
	GLuint vao; // 顶点数组对象
	GLuint vbo; // 顶点缓冲对象
	GLuint program; // 着色器程序
	std::string vshader; // 顶点着色器文件路径
	std::string fshader; // 片段着色器文件路径
	GLuint pLocation; // 顶点位置属性位置
	GLuint cLocation; // 顶点颜色属性位置
	GLuint nLocation; // 顶点法线属性位置
	GLuint modelLocation; // 模型矩阵uniform位置
	GLuint viewLocation; // 视图矩阵uniform位置
	GLuint projectionLocation; // 投影矩阵uniform位置
	GLuint shadowLocation; // 是否为阴影的uniform位置
	GLuint ambientOpen; // 环境光开关uniform位置
	GLuint DiffuseOpen; // 漫反射光开关uniform位置
	GLuint SpecularOpen; // 镜面光开关uniform位置
	GLuint enableClipLocation; // 裁剪开关uniform位置
	GLuint clipPlaneLocation; // 裁剪平面uniform位置
	GLuint clipModelMatrixLocation; // 裁剪模型矩阵uniform位置
	GLuint shadowAlphaLocation; // 阴影透明度uniform位置
};

// --- 场景对象 ---
GLObject meshObj;   // 主模型对象
GLObject groundObj; // 地面对象
GLObject wallObj;   // 墙体对象
Light *light = new Light(); // 光源
TriMesh *mesh = new TriMesh(); // 主模型
TriMesh *ground = new TriMesh(); // 地面
TriMesh *wall = new TriMesh();   // 墙体
Camera *camera = new Camera(); // 相机

// 绑定对象到着色器
// @param m: 需要绑定的TriMesh对象。
// @param obj: 用于存储OpenGL资源的GLObject。
// @param vshader, fshader: 着色器文件路径。
// 该函数为给定的TriMesh对象设置VAO和VBO，加载、编译和链接着色器，
// 并获取所有需要的属性和uniform变量的位置。
void bindObject(TriMesh *m, GLObject &obj, const std::string &vshader, const std::string &fshader)
{
	// 创建并绑定VAO
	glGenVertexArrays(1, &obj.vao);
	glBindVertexArray(obj.vao);

	// 创建并绑定VBO，并分配空间
	glGenBuffers(1, &obj.vbo);
	glBindBuffer(GL_ARRAY_BUFFER, obj.vbo);
	glBufferData(GL_ARRAY_BUFFER,
				 (m->getPoints().size() + m->getColors().size() + m->getNormals().size()) * sizeof(glm::vec3),
				 NULL,
				 GL_STATIC_DRAW);
	// 分别上传顶点位置、颜色和法线数据
	glBufferSubData(GL_ARRAY_BUFFER, 0, m->getPoints().size() * sizeof(glm::vec3), &m->getPoints()[0]);
	glBufferSubData(GL_ARRAY_BUFFER, m->getPoints().size() * sizeof(glm::vec3), m->getColors().size() * sizeof(glm::vec3), &m->getColors()[0]);
	glBufferSubData(GL_ARRAY_BUFFER, (m->getPoints().size() + m->getColors().size()) * sizeof(glm::vec3), m->getNormals().size() * sizeof(glm::vec3), &m->getNormals()[0]);

	// 初始化着色器
	obj.vshader = vshader;
	obj.fshader = fshader;
	obj.program = InitShader(obj.vshader.c_str(), obj.fshader.c_str());

	// 获取并启用顶点属性
	obj.pLocation = glGetAttribLocation(obj.program, "vPosition");
	glEnableVertexAttribArray(obj.pLocation);
	glVertexAttribPointer(obj.pLocation, 3, GL_FLOAT, GL_FALSE, 0, BUFFER_OFFSET(0));

	obj.cLocation = glGetAttribLocation(obj.program, "vColor");
	glEnableVertexAttribArray(obj.cLocation);
	glVertexAttribPointer(obj.cLocation, 3, GL_FLOAT, GL_FALSE, 0, BUFFER_OFFSET(m->getPoints().size() * sizeof(glm::vec3)));

	obj.nLocation = glGetAttribLocation(obj.program, "vNormal");
	glEnableVertexAttribArray(obj.nLocation);
	glVertexAttribPointer(obj.nLocation, 3, GL_FLOAT, GL_FALSE, 0, BUFFER_OFFSET((m->getPoints().size() + m->getColors().size()) * sizeof(glm::vec3)));

	// 获取uniform变量的位置
	obj.modelLocation = glGetUniformLocation(obj.program, "model");
	obj.viewLocation = glGetUniformLocation(obj.program, "view");
	obj.projectionLocation = glGetUniformLocation(obj.program, "projection");
	obj.shadowLocation = glGetUniformLocation(obj.program, "isShadow");
	obj.ambientOpen = glGetUniformLocation(obj.program, "ambientOpen");
	obj.DiffuseOpen = glGetUniformLocation(obj.program, "DiffuseOpen");
	obj.SpecularOpen = glGetUniformLocation(obj.program, "SpecularOpen");
	obj.enableClipLocation = glGetUniformLocation(obj.program, "enableClip");
	obj.clipPlaneLocation = glGetUniformLocation(obj.program, "clipPlane");
	obj.clipModelMatrixLocation = glGetUniformLocation(obj.program, "clipModelMatrix");
	obj.shadowAlphaLocation = glGetUniformLocation(obj.program, "shadowAlpha");
}

// 绑定光照和材质属性
// @param m: 包含材质信息的TriMesh对象。
// @param obj: 包含着色器程序句柄的GLObject。
// @param lt: 光源对象。
// @param cam: 相机对象。
// 该函数将物体的材质属性（环境光、漫反射、镜面反射、高光系数）和光源属性（位置、颜色）传递给着色器。
void bindLightAndMaterial(TriMesh *m, GLObject &obj, Light *lt, Camera *cam)
{
	// 传递相机位置
	glUniform3fv(glGetUniformLocation(obj.program, "eye_position"), 1, &cam->eye[0]);

	// 传递材质属性
	glm::vec4 meshAmbient = m->getAmbient();
	glm::vec4 meshDiffuse = m->getDiffuse();
	glm::vec4 meshSpecular = m->getSpecular();
	float meshShininess = m->getShininess();
	glUniform4fv(glGetUniformLocation(obj.program, "material.ambient"), 1, &meshAmbient[0]);
	glUniform4fv(glGetUniformLocation(obj.program, "material.diffuse"), 1, &meshDiffuse[0]);
	glUniform4fv(glGetUniformLocation(obj.program, "material.specular"), 1, &meshSpecular[0]);
	glUniform1f(glGetUniformLocation(obj.program, "material.shininess"), meshShininess);

	// 传递光源属性
	glm::vec4 lightAmbient = lt->getAmbient();
	glm::vec4 lightDiffuse = lt->getDiffuse();
	glm::vec4 lightSpecular = lt->getSpecular();
	glm::vec3 lightPosition = lt->getTranslation();
	glUniform4fv(glGetUniformLocation(obj.program, "light.ambient"), 1, &lightAmbient[0]);
	glUniform4fv(glGetUniformLocation(obj.program, "light.diffuse"), 1, &lightDiffuse[0]);
	glUniform4fv(glGetUniformLocation(obj.program, "light.specular"), 1, &lightSpecular[0]);
	glUniform3fv(glGetUniformLocation(obj.program, "light.position"), 1, &lightPosition[0]);
}

// 鼠标按钮回调函数
// 当鼠标左键被按下时，获取当前鼠标位置，并将其映射到场景中来移动光源。
void mouse_button_callback(GLFWwindow *window, int button, int action, int mods)
{
	if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
	{
		double x, y;
		glfwGetCursorPos(window, &x, &y);
		// 将屏幕坐标转换为归一化的设备坐标
		float half_winx = WIDTH / 2.0;
		float half_winy = HEIGHT / 2.0;
		float lx = float(x - half_winx) / half_winx;
		float ly = float(HEIGHT - y - half_winy) / half_winy;
		glm::vec3 pos = light->getTranslation();
		pos.x = lx;
		pos.y = std::max(ly, 0.2f); // 限制光源的最低高度
		light->setTranslation(pos);
	}
}

// 窗口尺寸变化回调函数
// 当窗口尺寸改变时，更新OpenGL的视口。
void framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
	glViewport(0, 0, width, height);
}

// 初始化函数
// 设置初始的场景状态，包括光源、模型、地面、墙体的属性，并预计算软阴影的采样点。
void init()
{
	std::string vshader = "shaders/vshader.glsl";
	std::string fshader = "shaders/fshader.glsl";

	// 初始化光源属性
	light->setTranslation(glm::vec3(0.5, 1.5, 1.5));
	light->setAmbient(glm::vec4(1.0, 1.0, 1.0, 1.0));
	light->setDiffuse(glm::vec4(1.0, 1.0, 1.0, 1.0));
	light->setSpecular(glm::vec4(1.0, 1.0, 1.0, 1.0));

	// 初始化主模型属性
	mesh->setTranslation(glm::vec3(0.0, 0.5, 0.0));
	mesh->setRotation(glm::vec3(0.0, 0.0, 0.0));
	mesh->setScale(glm::vec3(1.0, 1.0, 1.0));
	mesh->setAmbient(glm::vec4(0.2, 0.2, 0.2, 1.0));
	mesh->setDiffuse(glm::vec4(0.7, 0.7, 0.7, 1.0));
	mesh->setSpecular(glm::vec4(0.2, 0.2, 0.2, 1.0));
	mesh->setShininess(1.0);
	bindObject(mesh, meshObj, vshader, fshader);

	// 初始化地面
	ground->generateSquare(glm::vec3(0.8, 0.8, 0.8));
	ground->setRotation(glm::vec3(90.0, 0.0, 0.0));
	ground->setTranslation(glm::vec3(0.0, 0.0, 0.0));
	ground->setScale(glm::vec3(60.0, 60.0, 60.0));
	ground->setAmbient(glm::vec4(0.5, 0.5, 0.5, 1.0));
	ground->setDiffuse(glm::vec4(0.8, 0.8, 0.8, 1.0));
	ground->setSpecular(glm::vec4(0.05, 0.05, 0.05, 1.0));
	ground->setShininess(8.0);
	bindObject(ground, groundObj, vshader, fshader);
	glUseProgram(groundObj.program);
	glUniform1i(groundObj.ambientOpen, 1);
	glUniform1i(groundObj.DiffuseOpen, 1);
	glUniform1i(groundObj.SpecularOpen, 1);

	// 初始化墙体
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

	// 设置OpenGL初始状态
	glClearColor(0.5, 0.5, 0.5, 1.0); // 设置背景色
	glViewport(0, 0, WIDTH, HEIGHT);
	glUseProgram(meshObj.program);
	glUniform1i(meshObj.ambientOpen, 1);
	glUniform1i(meshObj.DiffuseOpen, 1);
	glUniform1i(meshObj.SpecularOpen, 1);

	// 预计算软阴影的采样点
	// 在一个以光源为中心、半径为lightRadius的球体内生成`numSamples`个随机采样点。
	// 采样点的权重根据其到球心的距离使用高斯函数计算，并进行归一化。
	const int numSamples = 72;
	const float lightRadius = 0.1f;
	std::default_random_engine generator;
	std::uniform_real_distribution<float> distribution(0.0, 1.0);
	float totalWeight = 0.0f;

	for (int i = 0; i < numSamples; ++i) {
		// 使用均匀分布的随机数在球体内生成采样点
		float u = distribution(generator);
		float v = distribution(generator);
		float theta = 2.0f * 3.14159265f * u;
		float phi = acos(2.0f * v - 1.0f);
		float r = lightRadius * cbrt(distribution(generator)); // 使用cbrt使采样点在球体内均匀分布
		float x = r * sin(phi) * cos(theta);
		float y = r * sin(phi) * sin(theta);
		float z = r * cos(phi);

		glm::vec3 offset = glm::vec3(x, y, z);
		float distance = glm::length(offset);
		float weight = exp(-distance * distance); // 高斯权重
		shadowSamples.push_back({offset, weight});
		totalWeight += weight;
	}

	// 归一化权重，并乘以一个系数来控制阴影的整体透明度
	for (int i = 0; i < numSamples; ++i) {
		shadowSamples[i].second = (shadowSamples[i].second / totalWeight) * 0.6f;
	}
}

// 核心绘制函数
// 每一帧都会调用此函数来渲染整个场景。
void drawMeshWithShadow()
{
	// 更新相机矩阵
	camera->updateCamera();
	camera->viewMatrix = camera->getViewMatrix();
	camera->projMatrix = camera->getProjectionMatrix(g_isOrtho);

	// --- 1. 绘制地面，并将模板缓冲中对应区域的值设为1 ---
	glBindVertexArray(groundObj.vao);
	glUseProgram(groundObj.program);
	glm::mat4 groundModel = ground->getModelMatrix();
	glUniformMatrix4fv(groundObj.modelLocation, 1, GL_FALSE, &groundModel[0][0]);
	glUniformMatrix4fv(groundObj.viewLocation, 1, GL_FALSE, &camera->viewMatrix[0][0]);
	glUniformMatrix4fv(groundObj.projectionLocation, 1, GL_FALSE, &camera->projMatrix[0][0]);
	glUniform1i(groundObj.shadowLocation, 0); // 不是阴影
	bindLightAndMaterial(ground, groundObj, light, camera);
	glStencilMask(0xFF); // 允许写入模板缓冲
	glStencilFunc(GL_ALWAYS, 1, 0xFF); // 总是通过模板测试
	glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE); // 测试通过时，将模板值替换为1
	glDrawArrays(GL_TRIANGLES, 0, ground->getPoints().size());

	// --- 2. 绘制墙体，并将模板缓冲中对应区域的值设为2 ---
	glBindVertexArray(wallObj.vao);
	glUseProgram(wallObj.program);
	glm::mat4 wallModel = wall->getModelMatrix();
	glUniformMatrix4fv(wallObj.modelLocation, 1, GL_FALSE, &wallModel[0][0]);
	glUniformMatrix4fv(wallObj.viewLocation, 1, GL_FALSE, &camera->viewMatrix[0][0]);
	glUniformMatrix4fv(wallObj.projectionLocation, 1, GL_FALSE, &camera->projMatrix[0][0]);
	glUniform1i(wallObj.shadowLocation, 0); // 不是阴影
	bindLightAndMaterial(wall, wallObj, light, camera);
	glStencilFunc(GL_ALWAYS, 2, 0xFF); // 总是通过模板测试
	glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE); // 测试通过时，将模板值替换为2
	glDrawArrays(GL_TRIANGLES, 0, wall->getPoints().size());

	// --- 3. 正常绘制主模型 ---
	glBindVertexArray(meshObj.vao);
	glUseProgram(meshObj.program);
	glm::mat4 modelMatrix = mesh->getModelMatrix();
	glUniformMatrix4fv(meshObj.modelLocation, 1, GL_FALSE, &modelMatrix[0][0]);
	glUniformMatrix4fv(meshObj.viewLocation, 1, GL_FALSE, &camera->viewMatrix[0][0]);
	glUniformMatrix4fv(meshObj.projectionLocation, 1, GL_FALSE, &camera->projMatrix[0][0]);
	glUniform1i(meshObj.shadowLocation, 0); // 不是阴影
	glStencilMask(0x00); // 禁止写入模板缓冲
	bindLightAndMaterial(mesh, meshObj, light, camera);
	glDrawArrays(GL_TRIANGLES, 0, mesh->getPoints().size());

	// --- 4. 绘制软阴影 ---
	glEnable(GL_BLEND); // 开启混合以实现半透明效果
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	// 启用多边形偏移，防止Z-fighting
	glEnable(GL_POLYGON_OFFSET_FILL);
	glPolygonOffset(-1.0f, -1.0f);
	glDepthMask(GL_FALSE); // 禁止写入深度缓冲，避免阴影之间互相遮挡

	glm::vec3 originalLightPos = light->getTranslation();

	// 遍历所有软阴影采样点
	for (const auto& sample : shadowSamples) {
		// 移动光源到采样点位置
		light->setTranslation(originalLightPos + sample.first);
		// 设置当前阴影的透明度
		glUniform1f(meshObj.shadowAlphaLocation, sample.second);

		// --- 4a. 绘制地面上的阴影 ---
		glUniform1i(meshObj.enableClipLocation, 1); // 启用裁剪
		glUniform4fv(meshObj.clipPlaneLocation, 1, &glm::vec4(0, 1, 0, 0)[0]); // 设置裁剪平面为y=0
		glUniformMatrix4fv(meshObj.clipModelMatrixLocation, 1, GL_FALSE, &modelMatrix[0][0]);

		glm::mat4 shadowMat = light->getShadowProjectionMatrix(); // 获取阴影投影矩阵
		glm::mat4 shadowModel = shadowMat * mesh->getModelMatrix();
		glUniformMatrix4fv(meshObj.modelLocation, 1, GL_FALSE, &shadowModel[0][0]);
		glUniformMatrix4fv(meshObj.viewLocation, 1, GL_FALSE, &camera->viewMatrix[0][0]);
		glUniformMatrix4fv(meshObj.projectionLocation, 1, GL_FALSE, &camera->projMatrix[0][0]);
		glUniform1i(meshObj.shadowLocation, 1); // 标记为阴影
		glStencilFunc(GL_EQUAL, 1, 0xFF); // 只在模板值为1的区域（地面）绘制
		glStencilMask(0x00); // 禁止写入模板缓冲
		glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
		glDrawArrays(GL_TRIANGLES, 0, mesh->getPoints().size());

		glUniform1i(meshObj.enableClipLocation, 0); // 禁用裁剪

		// --- 4b. 绘制墙体上的阴影 ---
		// 计算墙体平面的法线和方程
		glm::vec3 nWall = glm::vec3(glm::rotate(glm::mat4(1.0f), glm::radians(wall->getRotation().y), glm::vec3(0,1,0)) * glm::vec4(0,0,1,0));
		nWall = glm::normalize(nWall);
		glm::vec4 wallPlane = glm::vec4(nWall, -glm::dot(nWall, wall->getTranslation()));
		glm::mat4 shadowWall = light->getShadowProjectionMatrixForPlane(wallPlane) * mesh->getModelMatrix();
		glUniformMatrix4fv(meshObj.modelLocation, 1, GL_FALSE, &shadowWall[0][0]);
		glUniformMatrix4fv(meshObj.viewLocation, 1, GL_FALSE, &camera->viewMatrix[0][0]);
		glUniformMatrix4fv(meshObj.projectionLocation, 1, GL_FALSE, &camera->projMatrix[0][0]);
		glUniform1i(meshObj.shadowLocation, 1); // 标记为阴影
		glStencilFunc(GL_EQUAL, 2, 0xFF); // 只在模板值为2的区域（墙体）绘制
		glDrawArrays(GL_TRIANGLES, 0, mesh->getPoints().size());
	}

	// 恢复光源位置
	light->setTranslation(originalLightPos);

	// --- 5. 恢复OpenGL状态 ---
	glDepthMask(GL_TRUE); // 恢复深度写入
	glDisable(GL_POLYGON_OFFSET_FILL);
	glDisable(GL_BLEND);
	glStencilFunc(GL_ALWAYS, 0, 0xFF);
	glStencilMask(0xFF);
}

// 打印帮助信息
void printHelp()
{
	std::cout << "================================================" << std::endl;
	std::cout << "Mouse: left click to move light on screen" << std::endl;
	std::cout << "Light: Arrow keys X/Y, PageUp/PageDown Z" << std::endl;
	std::cout << "Camera: 2/3 left/right, 8/5 up/down, 1/7 forward/back" << std::endl;
	std::cout << "Wall: R/F forward/back, T/G yaw +-1 deg" << std::endl;
	std::cout << "q/a/w/s: load sphere/Pikachu/Squirtle/sphere_coarse" << std::endl;
	std::cout << "SPACE,u/U,i/I,o/O: camera reset/rotate/up/radius" << std::endl;
	std::cout << "================================================" << std::endl;
}

// 键盘回调函数
// 处理各种键盘输入，用于控制光源、相机、模型和墙体等。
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
		// 加载 sphere.off 模型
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
		// 加载 Pikachu.off 模型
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
		// 加载 Squirtle.off 模型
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
		// 加载 sphere_coarse.off 模型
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
	} else if (key == GLFW_KEY_R && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
		glm::vec3 t = wall->getTranslation(); t.z -= 0.5f; wall->setTranslation(t);
	} else if (key == GLFW_KEY_F && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
		glm::vec3 t = wall->getTranslation(); t.z += 0.5f; wall->setTranslation(t);
	} else if (key == GLFW_KEY_T && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
		glm::vec3 r = wall->getRotation(); r.y += 1.0f; wall->setRotation(r);
	} else if (key == GLFW_KEY_G && (action == GLFW_PRESS || action == GLFW_REPEAT)) {
		glm::vec3 r = wall->getRotation(); r.y -= 1.0f; wall->setRotation(r);
	} else if (key == GLFW_KEY_P && action == GLFW_PRESS) {
		g_isOrtho = !g_isOrtho;
	} else {
		camera->keyboard(key, action, mods);
	}
}

// 主函数
int main(int argc, char **argv)
{
	// 初始化GLFW
	glfwInit();
	// 设置OpenGL版本为3.3，核心模式
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	// 创建窗口
	GLFWwindow *window = glfwCreateWindow(WIDTH, HEIGHT, "2023040450_sunyiheng_Lab3", NULL, NULL);
	if (window == NULL)
	{
		std::cout << "Failed to create GLFW window" << std::endl;
		glfwTerminate();
		return -1;
	}
	glfwMakeContextCurrent(window);

	// 设置回调函数
	glfwSetKeyCallback(window, key_callback);
	glfwSetMouseButtonCallback(window, mouse_button_callback);
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

	// 初始化GLEW
	glewExperimental = GL_TRUE;
	if (glewInit() != GLEW_OK)
	{
		std::cout << "Failed to initialize GLEW" << std::endl;
		return -1;
	}

	// 打印帮助信息
	printHelp();

	// 加载初始模型
	mesh->readOff("./assets/sphere.off");
	mesh->fitBottomToY0();

	// 初始化场景
	init();

	// 主渲染循环
	while (!glfwWindowShouldClose(window))
	{
		// 清除颜色、深度和模板缓冲
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
		// 启用深度测试和模板测试
		glEnable(GL_DEPTH_TEST);
		glEnable(GL_STENCIL_TEST);

		// 绘制场景
		drawMeshWithShadow();

		// 交换缓冲并处理事件
		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	// 退出程序
	glfwTerminate();
	return 0;
}

//1111
