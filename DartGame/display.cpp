#define _CRT_SECURE_NO_WARNINGS
#include "callbacks.h"
#include "globals.h"

// 램프 셰이더 소스
static const char* lamp_vs_source = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
void main() {
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)";

static const char* lamp_fs_source = R"(
#version 330 core
out vec4 FragColor;
uniform vec3 lightColor;
void main() {
    FragColor = vec4(lightColor, 1.0); 
}
)";

static GLuint lampProgramID = 0;

// UI 렌더러 변수
static GLuint uiProgramID = 0;
static GLuint uiVAO = 0, uiVBO = 0;

static const char* ui_vs = R"(
#version 330 core
layout(location = 0) in vec2 aPos; // 0..1 quad
layout(location = 1) in vec2 aTex;
uniform mat4 projection;
uniform mat4 model;
out vec2 TexCoord;
void main() {
    gl_Position = projection * model * vec4(aPos.xy, 0.0, 1.0);
    TexCoord = aTex;
}
)";

static const char* ui_fs = R"(
#version 330 core
in vec2 TexCoord;
out vec4 FragColor;
uniform sampler2D uiTexture;
void main() {
    vec4 c = texture(uiTexture, TexCoord);
    FragColor = c;
}
)";

static const glm::vec3 fixedLightPos = glm::vec3(0.0f, 20.0f, 0.0f);
static const glm::vec3 fixedLightColor = glm::vec3(1.0f, 1.0f, 1.0f);
static const float fixedLightIntensity = 1.25f;
static const float fixedLampScale = 5.0f;

static void initLampShader() {
    GLuint vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &lamp_vs_source, NULL);
    glCompileShader(vs);
    GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &lamp_fs_source, NULL);
    glCompileShader(fs);
    lampProgramID = glCreateProgram();
    glAttachShader(lampProgramID, vs);
    glAttachShader(lampProgramID, fs);
    glLinkProgram(lampProgramID);
    glDeleteShader(vs);
    glDeleteShader(fs);
}

static void initUIRenderer() {
    if (uiProgramID) return;
    GLuint vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &ui_vs, NULL);
    glCompileShader(vs);
    GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &ui_fs, NULL);
    glCompileShader(fs);
    uiProgramID = glCreateProgram();
    glAttachShader(uiProgramID, vs);
    glAttachShader(uiProgramID, fs);
    glLinkProgram(uiProgramID);
    glDeleteShader(vs); glDeleteShader(fs);

    // unit quad (0..1)
    float quad[] = {
        0.0f, 0.0f,  0.0f, 0.0f,
        1.0f, 0.0f,  1.0f, 0.0f,
        1.0f, 1.0f,  1.0f, 1.0f,
        0.0f, 0.0f,  0.0f, 0.0f,
        1.0f, 1.0f,  1.0f, 1.0f,
        0.0f, 1.0f,  0.0f, 1.0f
    };
    glGenVertexArrays(1, &uiVAO);
    glGenBuffers(1, &uiVBO);
    glBindVertexArray(uiVAO);
    glBindBuffer(GL_ARRAY_BUFFER, uiVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glBindVertexArray(0);
}

static void renderText(float x, float y, void* font, const char* string) {
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glUseProgram(0);
    glRasterPos2f(x, y);
    for (const char* c = string; *c != '\0'; c++) glutBitmapCharacter(font, *c);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    g_Shader->use();
}

// 화면의 (x,y) 픽셀 좌표(왼쪽 하단 원점)와 w,h 픽셀 크기로 UI 텍스처를 그립니다.
static void drawUIImage(GLuint tex, float x, float y, float w, float h) {
    if (!tex) return;
    if (!uiProgramID) initUIRenderer();
    glm::mat4 proj = glm::ortho(0.0f, (float)windowWidth, 0.0f, (float)windowHeight);
    glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, 0.0f));
    model = glm::scale(model, glm::vec3(w, h, 1.0f));

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);

    glUseProgram(uiProgramID);
    glUniformMatrix4fv(glGetUniformLocation(uiProgramID, "projection"), 1, GL_FALSE, glm::value_ptr(proj));
    glUniformMatrix4fv(glGetUniformLocation(uiProgramID, "model"), 1, GL_FALSE, glm::value_ptr(model));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    glUniform1i(glGetUniformLocation(uiProgramID, "uiTexture"), 0);
    glBindVertexArray(uiVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);

    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glUseProgram(0);
}

//  화면 중심 기준으로 UI 그리기
static void drawUIImageCentered(GLuint tex, float centerX, float centerY, float w, float h) {
    float x = centerX - w * 0.5f;
    float y = centerY - h * 0.5f;
    drawUIImage(tex, x, y, w, h);
}

// 플레이어 정보 표시 (좌측: Player 1, 우측: Player 2)
static void drawPlayerInfo() {
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glUseProgram(0);
    
    // Player 1 정보 (좌측 상단)
    glColor3f(1.0f, 0.3f, 0.3f); // 빨간색
    char p1Info[100];
    
    // Player 1 - 현재 세트 점수
    snprintf(p1Info, sizeof(p1Info), "Player 1");
    glRasterPos2f(-0.95f, 0.95f);
    for (const char* c = p1Info; *c != '\0'; c++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    
    snprintf(p1Info, sizeof(p1Info), "Set Score: %d", player1SetPoints);
    glRasterPos2f(-0.95f, 0.90f);
    for (const char* c = p1Info; *c != '\0'; c++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    
    // Player 1 - 남은 횟수
    snprintf(p1Info, sizeof(p1Info), "Throws: %d/5", player1Throws);
    glRasterPos2f(-0.95f, 0.85f);
    for (const char* c = p1Info; *c != '\0'; c++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    
    // Player 1 - 세트 승수
    snprintf(p1Info, sizeof(p1Info), "Sets Won: %d", player1SetsWon);
    glRasterPos2f(-0.95f, 0.80f);
    for (const char* c = p1Info; *c != '\0'; c++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    
    // Player 2 정보 (우측 상단)
    glColor3f(0.3f, 0.3f, 1.0f); // 파란색
    char p2Info[100];
    
    // Player 2 - 현재 세트 점수
    snprintf(p2Info, sizeof(p2Info), "Player 2");
    glRasterPos2f(0.65f, 0.95f);
    for (const char* c = p2Info; *c != '\0'; c++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    
    snprintf(p2Info, sizeof(p2Info), "Set Score: %d", player2SetPoints);
    glRasterPos2f(0.65f, 0.90f);
    for (const char* c = p2Info; *c != '\0'; c++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    
    // Player 2 - 남은 횟수
    snprintf(p2Info, sizeof(p2Info), "Throws: %d/5", player2Throws);
    glRasterPos2f(0.65f, 0.85f);
    for (const char* c = p2Info; *c != '\0'; c++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    
    // Player 2 - 세트 승수
    snprintf(p2Info, sizeof(p2Info), "Sets Won: %d", player2SetsWon);
    glRasterPos2f(0.65f, 0.80f);
    for (const char* c = p2Info; *c != '\0'; c++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    
    glColor3f(1.0f, 1.0f, 1.0f); // 색상 리셋
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

namespace Game {
    void display() {
        if (lampProgramID == 0) initLampShader();

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        g_Shader->use();
        g_Shader->setVec3("lightPos", fixedLightPos);
        g_Shader->setVec3("lightColor", fixedLightColor * fixedLightIntensity);
        g_Shader->setVec3("viewPos", cameraPos);

        g_Shader->setInt("texture_diffuse", 0);
        g_Shader->setInt("texture_normal", 1);

        g_Shader->setVec3("objectColor", glm::vec3(1.0f, 1.0f, 1.0f));
        g_Shader->setFloat("tintFactor", 0.0f);

        glm::mat4 view;
        if (isIntroAnimation) {
            // 인트로 애니메이션: 방 중앙을 바라보는 카메라
            glm::vec3 center(0.0f, 0.0f, 0.0f);
            view = glm::lookAt(cameraPos, center, cameraUp);
        } else if (isCameraMode) {
            view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
        } else {
            view = glm::lookAt(cameraPos, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        }

        glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)windowWidth / (float)windowHeight, 0.1f, 100.0f);
        g_Shader->setMat4("view", view);
        g_Shader->setMat4("projection", projection);

        // ==========================================
        // 1. 바닥 (Floor) 그리기
        // ==========================================
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, texFloor);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, texFloorNormal);

        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(0.0f, -10.0f, 0.0f));
        model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        model = glm::scale(model, glm::vec3(40.0f, 40.0f, 1.0f));
        g_Shader->setMat4("model", model);
        g_Plane->draw();

        // ==========================================
        // 2. 천장 (Ceiling) 그리기
        // ==========================================
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, texFloor);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, texFloorNormal);

        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(0.0f, 30.0f, 0.0f));
        model = glm::rotate(model, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        model = glm::scale(model, glm::vec3(40.0f, 40.0f, 1.0f));
        g_Shader->setMat4("model", model);
        g_Plane->draw();

        // ==========================================
        // 3. 벽 (Walls) 그리기
        // ==========================================
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, texWall);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, texWallNormal);

        // [뒷벽 - 다트판 뒤]
        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(0.0f, 10.0f, -20.0f));
        model = glm::scale(model, glm::vec3(40.0f, 40.0f, 1.0f));
        g_Shader->setMat4("model", model);
        g_Plane->draw();

        // [앞벽 - 플레이어 뒤]
        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(0.0f, 10.0f, 20.0f));
        model = glm::rotate(model, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, glm::vec3(40.0f, 40.0f, 1.0f));
        g_Shader->setMat4("model", model);
        g_Plane->draw();

        // [왼쪽 벽]
        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(-20.0f, 10.0f, 0.0f));
        model = glm::rotate(model, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, glm::vec3(40.0f, 40.0f, 1.0f));
        g_Shader->setMat4("model", model);
        g_Plane->draw();

        // [오른쪽 벽]
        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(20.0f, 10.0f, 0.0f));
        model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, glm::vec3(40.0f, 40.0f, 1.0f));
        g_Shader->setMat4("model", model);
        g_Plane->draw();

        // ==========================================
        // 4. 다트판
        // ==========================================
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, texBoard);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, texBoardNormal);

        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(0.0f, 0.0f, -10.0f));
        model = glm::rotate(model, glm::radians(boardRotAngle), glm::vec3(0.0f, 0.0f, 1.0f));
        model = glm::scale(model, glm::vec3(5.0f, 5.0f, 1.0f));
        g_Shader->setMat4("model", model);
        g_Board->draw();

        // ==========================================
        // 박혀있는 다트들 렌더
        // ==========================================
        for (const StuckDart& sd : g_StuckDarts) {
            g_Shader->use();

            GLuint dartTex = (sd.player == 2) ? texDartBlue : texDart;
            glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, dartTex);
            glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, texDefaultNormal);

            glm::mat4 m(1.0f);

            if (sd.scored && sd.attachedToBoard) {
                glm::mat4 boardModel = glm::mat4(1.0f);
                boardModel = glm::translate(boardModel, glm::vec3(0.0f, 0.0f, -10.0f));
                boardModel = glm::rotate(boardModel, glm::radians(boardRotAngle), glm::vec3(0.0f, 0.0f, 1.0f));
                boardModel = glm::scale(boardModel, glm::vec3(5.0f, 5.0f, 1.0f));

                const float offset = 0.02f;
                glm::vec3 localWithOffset = sd.localPos + glm::vec3(0.0f, 0.0f, offset);
                glm::vec3 worldPos = glm::vec3(boardModel * glm::vec4(localWithOffset, 1.0f));

                m = glm::translate(glm::mat4(1.0f), worldPos);

                glm::mat3 boardRotMatCurr = glm::mat3(glm::rotate(glm::mat4(1.0f), glm::radians(boardRotAngle), glm::vec3(0,0,1)));
                glm::vec3 worldDir = boardRotMatCurr * sd.localDir;
                if (glm::length(worldDir) < 1e-6f) worldDir = glm::vec3(0.0f, 0.0f, -1.0f);
                else worldDir = glm::normalize(worldDir);

                float pitch = glm::degrees(asin(glm::clamp(worldDir.y, -1.0f, 1.0f)));
                float yaw = glm::degrees(atan2(worldDir.x, -worldDir.z));

                m = glm::rotate(m, glm::radians(-yaw), glm::vec3(0, 1, 0));
                m = glm::rotate(m, glm::radians(pitch), glm::vec3(1, 0, 0));
                m = glm::rotate(m, glm::radians(180.0f), glm::vec3(1, 0, 0));
            } else {
                m = glm::translate(m, sd.worldPos);

                glm::vec3 wd = sd.worldDir;
                if (glm::length(wd) < 1e-6f) wd = glm::vec3(0.0f, 0.0f, -1.0f);
                else wd = glm::normalize(wd);

                float pitch = glm::degrees(asin(glm::clamp(wd.y, -1.0f, 1.0f)));
                float yaw = glm::degrees(atan2(wd.x, -wd.z));

                m = glm::rotate(m, glm::radians(-yaw), glm::vec3(0, 1, 0));
                m = glm::rotate(m, glm::radians(pitch), glm::vec3(1, 0, 0));
                m = glm::rotate(m, glm::radians(180.0f), glm::vec3(1, 0, 0));
            }

            const glm::vec3 dartScale(0.2f, 0.2f, 0.2f);
            m = glm::scale(m, dartScale);
            g_Shader->setMat4("model", m);
            g_DartShape->draw();
        }

        // ==========================================
        // 5. 현재 날아가는/조준 중인 다트
        // ==========================================
        if (isFired || (!isFired && !isResetting && !matchOver)) {
            g_Shader->use();

            g_Shader->setInt("texture_diffuse", 0);
            g_Shader->setInt("texture_normal", 1);

            bool preview = !isFired;
            int displayPlayer = preview ? currentPlayer : activeThrowPlayer;

            if (displayPlayer == 2) {
                g_Shader->setVec3("objectColor", glm::vec3(1.0f, 1.0f, 1.0f));
                g_Shader->setFloat("tintFactor", 0.0f);
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, texDartBlue ? texDartBlue : texDart);
            } else {
                g_Shader->setVec3("objectColor", glm::vec3(1.0f, 1.0f, 1.0f));
                g_Shader->setFloat("tintFactor", 0.0f);
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, texDart);
            }

            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, texDefaultNormal);

            glm::mat4 m = glm::mat4(1.0f);
            glm::vec3 pos = preview ? dartStartPos : dartWorldPos;
            m = glm::translate(m, pos);

            float pitch = currentDartAim.x;
            float yaw = currentDartAim.y;
            if (!preview && isFired) pitch -= dartTime * 15.0f;

            m = glm::rotate(m, glm::radians(-yaw), glm::vec3(0, 1, 0));
            m = glm::rotate(m, glm::radians(pitch), glm::vec3(1, 0, 0));
            m = glm::rotate(m, glm::radians(180.0f), glm::vec3(1, 0, 0));

            const glm::vec3 dartScale(0.2f, 0.2f, 0.2f);
            m = glm::scale(m, dartScale);
            g_Shader->setMat4("model", m);
            g_DartShape->draw();

            g_Shader->setFloat("tintFactor", 0.0f);
            g_Shader->setVec3("objectColor", glm::vec3(1.0f,1.0f,1.0f));
        }

        // ==========================================
        // 조명
        // ==========================================
        glUseProgram(lampProgramID);
        glUniformMatrix4fv(glGetUniformLocation(lampProgramID, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(lampProgramID, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glm::vec3 lampColorScaled = fixedLightColor * fixedLightIntensity;
        glUniform3f(glGetUniformLocation(lampProgramID, "lightColor"), lampColorScaled.r, lampColorScaled.g, lampColorScaled.b);
        glUniform1f(glGetUniformLocation(lampProgramID, "lightIntensity"), 1.0f);

        model = glm::mat4(1.0f);
        model = glm::translate(model, fixedLightPos);
        model = glm::scale(model, glm::vec3(fixedLampScale, fixedLampScale, fixedLampScale));
        glUniformMatrix4fv(glGetUniformLocation(lampProgramID, "model"), 1, GL_FALSE, glm::value_ptr(model));
        g_LightObj->draw();

        // ==========================================
        // UI: 플레이어 정보 표시 (좌측/우측)
        // ==========================================
        drawPlayerInfo();

        // ==========================================
        // UI: 중앙 이미지 표시 (턴/세트승리/게임승리)
        // ==========================================
        if (uiTimer > 0.0f && uiTexture != 0) {
            float uiW = (float)windowWidth * 0.4f;
            float uiH = uiW * 0.5f;
            float centerX = (float)windowWidth * 0.5f;
            float centerY = (float)windowHeight * 0.5f;
            drawUIImageCentered(uiTexture, centerX, centerY, uiW, uiH);
        }

        glutSwapBuffers();
    }
}