// Sets the shaders and their constants. Function names are provisional.
#include "engine.h"
#include "classes.h"
#include "direct3d.h"
#include "pool_elements.h"

void ERenderer::SetVertexShader(unsigned int id) // 0x0067ec20
{
    if (id != m_vertexShader) {
        SetStreams(0, 0, 0);
        EPoolElement0x18_67d140 *shader = m_vertexShaders->ElementTryToGet(id);
        if (shader)
            m_owner->m_device->SetVertexShader(shader->m_shader);
        else
            m_owner->m_device->SetVertexShader(0);
        m_vertexShader = id;
    }
}

void ERenderer::SetPixelShader(unsigned int id) // 0x0067ed00
{
    if (id != m_pixelShader) {
        if (!id) {
            m_owner->m_device->SetPixelShader(0);
        } else {
            EPoolElement0x4c_67d1e0 *shader = m_pixelShaders->ElementGet(id);
            m_owner->m_device->SetPixelShader(shader->m_shader);
        }
        m_pixelShader = id;
        m_pixelConstantsSet->ClearAll();
    }
}

// Sends the constants only if one of them has changed.
void ERenderer::SetVertexConstants(int first, const EShaderConstant *data, int count) // 0x0067ee30
{
    bool changed = false;
    for (int i = 0; i < count; i++) {
        if (!m_vertexConstantsSet->IsSet(i + first) || m_vertexConstants[i + first] != data[i]) {
            changed = true;
            break;
        }
    }
    if (!changed)
        return;
    m_owner->m_device->SetVertexShaderConstantF(first, &data->x, count);
    for (int i = 0; i < count; i++)
        m_vertexConstantsSet->Set(i + first);
    memcpy(&m_vertexConstants[first], data, count * sizeof(EShaderConstant));
}

void ERenderer::SetPixelConstants(int first, const EShaderConstant *data, int count) // 0x0067efa0
{
    bool changed = false;
    for (int i = 0; i < count; i++) {
        if (!m_pixelConstantsSet->IsSet(i + first) || m_pixelConstants[i + first] != data[i]) {
            changed = true;
            break;
        }
    }
    if (!changed)
        return;
    m_owner->m_device->SetPixelShaderConstantF(first, &data->x, count);
    for (int i = 0; i < count; i++)
        m_pixelConstantsSet->Set(i + first);
    memcpy(&m_pixelConstants[first], data, count * sizeof(EShaderConstant));
}

// Sets constants by their place in the shader's own table.
void ERenderer::SetNamedConstants(int index, const EShaderConstant *data, int count) // 0x0067d2a0
{
    if (!m_pixelShader)
        return;
    EPoolElement0x4c_67d1e0 *shader = m_pixelShaders->ElementGet(m_pixelShader);
    if (shader) {
        EShaderConstantTable *constants = shader->m_constants;
        if (constants)
            constants->SetVectorArray(m_owner->m_device, shader->m_handles[index], data, count);
    }
}

bool EShaderConstant::operator!=(const EShaderConstant &c) const // 0x006813a0
{
    return !(x == c.x && y == c.y && z == c.z && w == c.w);
}
