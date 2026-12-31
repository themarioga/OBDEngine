#include "TParticleSystem.h"

TParticleSystem::TParticleSystem(GLuint programID) : TEntity() {
    ownProgram = programID;
    program = 0;
    local = false;
    viewProjectionID = -1;

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*) offsetof(Vertex, position));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*) offsetof(Vertex, color));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*) offsetof(Vertex, uv));
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

TParticleSystem::~TParticleSystem() {
    setParticles(std::vector<TParticle*>());
    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);
}

void TParticleSystem::beginDraw() {
    if (particles.empty()) return;
    if (!cache.canQueueTransparent()) cache.flushMeshes();
    TCache::OwnProgram own(cache, ownProgram);

    GLuint current = cache.getID(OBDEnums::OpenGLIDs::CURRENT_PROGRAM_ID);
    if (current != program) {
        program = current;
        viewProjectionID = glGetUniformLocation(program, "VP");
        if (viewProjectionID == -1) std::cerr << "Aviso: las particulas necesitan su propio shader: el de su nodo, o el que se da al crearlas" << std::endl;
    }
    if (viewProjectionID == -1) return;

    // From back to front, because they are transparent
    const glm::mat4 &view = *cache.getViewMatrix();
    const glm::vec3 right(view[0][0], view[1][0], view[2][0]), up(view[0][1], view[1][1], view[2][1]);
    const glm::mat4 world = local ? cache.getMatrixStack().top() : glm::mat4(1);
    sorted.clear();
    for (std::vector<TParticle*>::iterator it = particles.begin(); it != particles.end(); ++it) {
        sorted.push_back(std::make_pair(cache.getDepth(glm::vec3(world * glm::vec4((*it)->getPosition(), 1))), *it));
    }
    std::stable_sort(sorted.begin(), sorted.end(), [](const std::pair<f32, TParticle*> &a, const std::pair<f32, TParticle*> &b) {
        return a.first < b.first;
    });

    static const glm::vec2 corners[] = {glm::vec2(0, 0), glm::vec2(1, 0), glm::vec2(1, 1), glm::vec2(0, 0), glm::vec2(1, 1), glm::vec2(0, 1)};
    vertices.clear();
    for (size_t i = 0; i < sorted.size(); i++) {
        TParticle *p = sorted[i].second;
        const glm::vec3 center(world * glm::vec4(p->getPosition(), 1)), x = right * p->getSize().x, y = up * p->getSize().y;
        const glm::vec4 color = p->getColor().getRGBA();
        for (i32 c = 0; c < 6; c++) {
            Vertex v = {center + x * (corners[c].x - 0.5f) + y * (corners[c].y - 0.5f), color, corners[c]};
            vertices.push_back(v);
        }
    }

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STREAM_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    if (cache.canQueueTransparent()) {
        cache.queueTransparent(this, sorted[0].first, true);
        return;
    }
    drawTransparent(-INFINITY, INFINITY);
}

size_t TParticleSystem::firstAfter(f32 depth) {
    return std::upper_bound(sorted.begin(), sorted.end(), depth, [](f32 d, const std::pair<f32, TParticle*> &p) {
        return d < p.first;
    }) - sorted.begin();
}

f32 TParticleSystem::nextDepth(f32 after) {
    const size_t i = firstAfter(after);
    return i < sorted.size() ? sorted[i].first : INFINITY;
}

void TParticleSystem::drawTransparent(f32 from, f32 to) {
    const size_t first = firstAfter(from), last = firstAfter(to);
    if (first >= last) return;
    glUniformMatrix4fv(viewProjectionID, 1, GL_FALSE, &cache.getViewProjectionMatrix()[0][0]);

    // The scene hides them, but they do not hide anything
    glDepthMask(GL_FALSE);
    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 6 * first, 6 * (last - first));
    glBindVertexArray(0);
    glDepthMask(GL_TRUE);
}

void TParticleSystem::endDraw() {
    
}

void TParticleSystem::setLocal(bool l) {
    local = l;
}

void TParticleSystem::setParticles(std::vector<TParticle*> newParticles) {
    // The particles belong to the system: delete the ones that are no longer used
    for (std::vector<TParticle*>::iterator it = particles.begin(); it != particles.end(); ++it) {
        if (std::find(newParticles.begin(), newParticles.end(), *it) == newParticles.end()) delete *it;
    }
    particles = newParticles;
}

std::vector<TParticle*> &TParticleSystem::getParticles() {
    return particles;
}