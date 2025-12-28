//
// Camera.cpp
//
// 该文件实现了相机类，用于管理3D场景的视图和投影变换。
// 主要功能包括：
// 1. 生成视图矩阵(View Matrix)和投影矩阵(Projection Matrix)。
// 2. 支持正交投影和透视投影之间的切换。
// 3. 实现相机交互，包括通过键盘控制相机的旋转、缩放和重置。
// 4. 提供相机平移功能。
// 5. 封装了glm库的矩阵变换，简化在主程序中的调用。
//
#include "Camera.h"

// 默认构造函数
// 初始化相机的各项参数，并调用 updateCamera() 来计算初始的相机位置和方向。
Camera::Camera() { updateCamera(); };

// 析构函数
Camera::~Camera() {}

// 获取视图矩阵
// @return 返回一个 mat4 类型的视图矩阵。
// 该函数通过调用 lookAt 函数，使用当前的相机位置(eye)、目标点(at)和上方向(up)向量来生成视图矩阵。
glm::mat4 Camera::getViewMatrix()
{
	return this->lookAt(eye, at, up);
}

// 获取投影矩阵
// @param isOrtho: 一个布尔值，为 true 时返回正交投影矩阵，为 false 时返回透视投影矩阵。
// @return 返回一个 mat4 类型的投影矩阵。
glm::mat4 Camera::getProjectionMatrix(bool isOrtho)
{
	if (isOrtho) {
		// 如果是正交投影，使用 ortho 函数生成正交投影矩阵
		return this->ortho(-scale, scale, -scale, scale, this->zNear, this->zFar);
	}
	else {
		// 如果是透视投影，使用 perspective 函数生成透视投影矩阵
		return this->perspective(fov, aspect, this->zNear, this->zFar);
	}
}

// lookAt 函数的封装
// @param eye: 相机的位置。
// @param at: 相机观察的目标点。
// @param up: 相机的上方向向量。
// @return 返回一个 mat4 类型的视图矩阵。
// 这个函数模拟了 glm::lookAt 的功能，但接受 vec4 类型的参数，并在内部转换为 vec3 以调用 glm 库。
glm::mat4 Camera::lookAt(const glm::vec4& eye, const glm::vec4& at, const glm::vec4& up)
{
	glm::vec3 eye_3 = eye;
	glm::vec3 at_3 = at;
	glm::vec3 up_3 = up;
	glm::mat4 view = glm::lookAt(eye_3, at_3, up_3);
	return view;
}

// 生成正交投影矩阵
// @param left, right, bottom, top, zNear, zFar: 定义视景体的六个裁剪平面。
// @return 返回一个 mat4 类型的正交投影矩阵。
// 该函数手动构建一个正交投影矩阵，并进行转置以匹配OpenGL的列主序存储。
glm::mat4 Camera::ortho(const GLfloat left, const GLfloat right,
	const GLfloat bottom, const GLfloat top,
	const GLfloat zNear, const GLfloat zFar)
{
	glm::mat4 c = glm::mat4(1.0f);
	c[0][0] = 2.0 / (right - left);
	c[1][1] = 2.0 / (top - bottom);
	c[2][2] = -2.0 / (zFar - zNear);
	c[3][3] = 1.0;
	c[0][3] = -(right + left) / (right - left);
	c[1][3] = -(top + bottom) / (top - bottom);
	c[2][3] = -(zFar + zNear) / (zFar - zNear);
	c = glm::transpose(c);
	return c;
}

// 生成透视投影矩阵
// @param fovy: 垂直视场角（Field of View in Y direction）。
// @param aspect: 视口的宽高比。
// @param zNear, zFar: 近裁剪面和远裁剪面的距离。
// @return 返回一个 mat4 类型的透视投影矩阵。
// 该函数根据视场角和宽高比计算出视景体的 top 和 right 参数，然后构建标准的透视投影矩阵。
glm::mat4 Camera::perspective(const GLfloat fovy, const GLfloat aspect,
	const GLfloat zNear, const GLfloat zFar)
{
	GLfloat top = tan(fovy * M_PI / 180 / 2) * zNear;
	GLfloat right = top * aspect;

	glm::mat4 c = glm::mat4(1.0f);
	c[0][0] = zNear / right;
	c[1][1] = zNear / top;
	c[2][2] = -(zFar + zNear) / (zFar - zNear);
	c[2][3] = -(2.0 * zFar * zNear) / (zFar - zNear);
	c[3][2] = -1.0;
	c[3][3] = 0.0;
	c = glm::transpose(c);
	return c;
}

// 生成一个基于视锥体参数的透视投影矩阵
// @param left, right, bottom, top, zNear, zFar: 定义视锥体的六个裁剪平面。
// @return 返回一个 mat4 类型的透视投影矩阵。
// 这个函数直接使用视锥体的边界参数来构造投影矩阵。
glm::mat4 Camera::frustum(const GLfloat left, const GLfloat right,
	const GLfloat bottom, const GLfloat top,
	const GLfloat zNear, const GLfloat zFar)
{
	// 任意视锥体矩阵
	glm::mat4 c = glm::mat4(1.0f);
	c[0][0] = 2.0 * zNear / (right - left);
	c[0][2] = (right + left) / (right - left);
	c[1][1] = 2.0 * zNear / (top - bottom);
	c[1][2] = (top + bottom) / (top - bottom);
	c[2][2] = -(zFar + zNear) / (zFar - zNear);
	c[2][3] = -2.0 * zFar * zNear / (zFar - zNear);
	c[3][2] = -1.0;
	c[3][3] = 0.0;
	c = glm::transpose(c);
	return c;
}


// 更新相机状态
// 根据当前的半径(radius)、水平旋转角(rotateAngle)和垂直俯仰角(upAngle)来重新计算相机的位置(eye)。
// 当俯仰角超过±90度时，会反转上方向向量(up.y)，以防止万向节死锁（Gimbal Lock）导致的画面翻转。
void Camera::updateCamera()
{
	// 默认的上方向
	up = glm::vec4(0.0, 1.0, 0.0, 0.0);
	// 处理俯仰角超过±90度的情况
	if (upAngle > 90){
		up.y = -1;
	}
	else if (upAngle < -90){
		up.y = -1;
	}

	// 使用球面坐标计算相机位置
	float eyex = radius * cos(upAngle * M_PI / 180.0) * sin(rotateAngle * M_PI / 180.0);
	float eyey = radius * sin(upAngle * M_PI / 180.0);
	float eyez = radius * cos(upAngle * M_PI / 180.0) * cos(rotateAngle * M_PI / 180.0);

	eye = glm::vec4(eyex, eyey, eyez, 1.0);
	// 目标点始终在原点
	at = glm::vec4(0.0, 0.0, 0.0, 1.0);
}

// 键盘输入处理
// @param key: 被按下的键。
// @param action: 按键的动作（按下、释放、重复）。
// @param mode: 修饰键（如 Shift, Ctrl, Alt）。
// 该函数处理与相机控制相关的键盘输入：
// U/Shift+U: 水平旋转相机。
// I/Shift+I: 垂直旋转相机。
// O/Shift+O: 缩放相机（改变半径）。
// SPACE: 重置相机到初始状态。
void Camera::keyboard(int key, int action, int mode)
{
	// --- 相机控制 ---
	if (key == GLFW_KEY_U && action == GLFW_PRESS && mode == 0x0000)
	{
		// 增加旋转角
		rotateAngle += 5.0;
	}
	else if (key == GLFW_KEY_U && action == GLFW_PRESS && mode == GLFW_MOD_SHIFT)
	{
		// 减小旋转角
		rotateAngle -= 5.0;
	}
	else if (key == GLFW_KEY_I && action == GLFW_PRESS && mode == 0x0000)
	{
		// 增加俯仰角
		upAngle += 5.0;
		if (upAngle > 180) upAngle = 180;
	}
	else if (key == GLFW_KEY_I && action == GLFW_PRESS && mode == GLFW_MOD_SHIFT)
	{
		// 减小俯仰角
		upAngle -= 5.0;
		if (upAngle < -180) upAngle = -180;
	}
	else if (key == GLFW_KEY_O && action == GLFW_PRESS && mode == 0x0000)
	{
		// 增加半径（拉远）
		radius += 0.1;
	}
	else if (key == GLFW_KEY_O && action == GLFW_PRESS && mode == GLFW_MOD_SHIFT)
	{
		// 减小半径（拉近）
		radius -= 0.1;
	}
	else if (key == GLFW_KEY_SPACE && action == GLFW_PRESS && mode == 0x0000)
	{
		// 重置相机参数
		radius = 4.0;
		rotateAngle = 0.0;
		upAngle = 0.0;
		fov = 45.0;
		aspect = 1.0;
		scale = 1.5;
	}
}

// 平移相机
// @param d: 一个 vec3 类型的位移向量。
// 该函数将相机的位置(eye)和目标点(at)同时按照给定的位移向量进行平移，从而保持观察方向不变。
void Camera::translate(const glm::vec3& d)
{
	eye += glm::vec4(d, 0.0f);
	at += glm::vec4(d, 0.0f);
}