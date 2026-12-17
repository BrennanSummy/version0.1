#pragma once

#include <QOpenGLVertexArrayObject>
#include <QOpenGLBuffer>
#include <QOpenGLFunctions_3_3_Core> // Update version if necessary
#include <QOpenGLShaderProgram>
#include <vector>
#include "structs.h"

class Mesh: protected QOpenGLFunctions_3_3_Core
{
    public:
        Mesh();
        ~Mesh();
        void init(const std::vector<float>& vertData, const std::vector<unsigned int>& indices, QOpenGLShaderProgram* shader);
        // Update VBO
        void updateVertData(const std::vector<float>& newVerts);
        void additiveUpdateVertData(Position delta);
        void loadBufferToVert();
        std::vector<Position> readCurrentVerts();
        void writeCurrentVertsWithPositions(std::vector<Position> verts);
        // Update EBO
        void updateIndexData(const std::vector<unsigned int>& newIndices);
        void draw(GLenum mode, int indexCount);
        void destroy();
    private:
        QOpenGLBuffer m_vbo;
        QOpenGLVertexArrayObject m_vao;
        QOpenGLBuffer m_ebo;
        std::vector<float> m_currentVertData;
        std::vector<float> m_bufferVertData;
        std::vector<unsigned int> m_currentIndexData;
        void loadVertData(const std::vector<float> inputVector);
};