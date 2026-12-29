////////////////////////////////////////////////////////////
// Copyright 2014-2025 Cristian Glez <Cristian.glez.m@gmail.com>
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//  http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
////////////////////////////////////////////////////////////

#ifndef NBODYSIM_HPP
#define NBODYSIM_HPP

#include <SFML/Graphics.hpp>
#include <SFML/Graphics/VertexBuffer.hpp>

#include <vector>
#include <string>
#include <random>

#include "Particle.hpp"
#include "BarnesHutTree.hpp"
#include "ParallelFor.hpp"

class NbodySim{
    public:
        NbodySim(std::size_t numParticles);
        void run() noexcept;
        void handleInput(const sf::Event& e) noexcept;
        void update(sf::Time dt) noexcept;
        void updateFPS(sf::Time dt) noexcept;
        void render() noexcept;
        sf::FloatRect updateBounds(const sf::View& view) noexcept;
        ~NbodySim() = default;
    private:
        sf::RenderWindow win;
        sf::FloatRect bounds;
        std::vector<Particle> particles;
        BarnesHutTree bht;
        float mass;
        sf::Font FPSFont;
        sf::Text FPSText;
        sf::Text sizeText;
        sf::Text massText;
        sf::VertexBuffer m_particleVertices;
        std::size_t m_particleVertexCapacity;
        std::vector<sf::Vertex> m_particleVertexData;
        std::vector<sf::Vector2f> m_accelerations;
        ParallelFor m_forceWorkers;
        bool fastGen;
        bool renderQuadtree;
        bool blackHole;
        static std::mt19937 engine;
        std::uniform_real_distribution<> diceForX;
        std::uniform_real_distribution<> diceForY;
        std::uniform_real_distribution<> diceForMass;
        static const sf::Time TimePerFrame;
        sf::Time FPSUpdateTime;
        std::size_t FPSNumFrames;
};

#endif // NBODYSIM_HPP
