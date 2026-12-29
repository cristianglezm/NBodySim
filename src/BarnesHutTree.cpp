#include "BarnesHutTree.hpp"

#include <algorithm>
#include <cmath>

    BarnesHutTree::BarnesHutTree(const sf::FloatRect& b)
    : mass(0.0)
    , particles()
    , hasParticles(false)
    , weightedPositionX(0.0)
    , weightedPositionY(0.0)
    , bounds(b)
    , level(0)
    , maxLevel(32)
    , maxCapacity(1)
    , centerOfMass()
    , nodes(){
        for(auto i=0u;i<nodes.size();++i){
            nodes[i] = nullptr;
        }
    }
    void BarnesHutTree::insert(Particle* p) noexcept{
        hasParticles = true;
        if(isSplit()){
            int index = getNodeIndex(p);
            if(index != -1 ){
                nodes[index]->insert(p);
                return;
            }
        }
        particles.emplace_back(p);
        mass = p->getMass();
        centerOfMass = p->getPosition();
        if(particles.size() > maxCapacity && level < maxLevel){
            if(!isSplit()){
                split();
            }
            particles.erase(std::remove_if(std::begin(particles),std::end(particles),
                [&](Particle* i){
                    int index = getNodeIndex(i);
                    if(index != -1){
                        nodes[index]->insert(i);
                        mass = 0.0;
                        centerOfMass = sf::Vector2f();
                        return true;
                    }
                    return false;
                }),std::end(particles));
        }
    }
    BarnesHutTree::container BarnesHutTree::retrieve(Particle* p) noexcept{
        container pList;
        retrieve(p,pList);
        return pList;
    }
    void BarnesHutTree::retrieve(Particle* p,container& pList) noexcept{
        container internDst;
        int index = getNodeIndex(p);
        if(index != -1 && nodes[0] != nullptr){
            nodes[index]->retrieve(p,internDst);
        }
        std::sort(std::begin(particles),std::end(particles));
        std::sort(std::begin(internDst),std::end(internDst));
        std::merge(std::begin(particles),std::end(particles), 
                    std::begin(internDst),std::end(internDst),
                    std::back_inserter(pList));
    }
    bool BarnesHutTree::isSplit() const noexcept{
        return (nodes[0] != nullptr);
    }
    void BarnesHutTree::clear() noexcept{
        if(!hasParticles){
            return;
        }
        particles.clear();
        hasParticles = false;
        mass = 0.0;
        weightedPositionX = 0.0;
        weightedPositionY = 0.0;
        centerOfMass = sf::Vector2f();
        if(isSplit()){
            for(auto i=0u;i<nodes.size();++i) {
                if(nodes[i]->hasParticles){
                    nodes[i]->clear();
                }
            }
        }
    }
    void BarnesHutTree::setMaxCapacity(std::size_t maxCap){
        maxCapacity = maxCap;
        if(isSplit()){
            for(auto i=0u;i<nodes.size();++i){
                nodes[i]->setMaxCapacity(maxCapacity);
            }
        }
    }
    const std::size_t& BarnesHutTree::getMaxCapacity() const noexcept{
        return maxCapacity;
    }
    void BarnesHutTree::setMaxLevel(std::size_t maxLvl){
        maxLevel = maxLvl;
        if(isSplit()){
            for(auto i=0u;i<nodes.size();++i){
                nodes[i]->setMaxLevel(maxLevel);
            }
        }
    }
    const std::size_t& BarnesHutTree::getMaxLevel() const noexcept{
        return maxLevel;
    }
    sf::Vector2f BarnesHutTree::calcForce(const Particle* p, double G, double softening) const noexcept{
        sf::Vector2f result;
        if(!hasParticles || mass == 0.0){
            return result;
        }
        const auto addForce = [&](double sourceMass, const sf::Vector2f& sourcePosition){
            const double dx = sourcePosition.x - p->getPosition().x;
            const double dy = sourcePosition.y - p->getPosition().y;
            const double distanceSquared = dx * dx + dy * dy;
            if(distanceSquared == 0.0){
                return sf::Vector2f();
            }
            const double softenedDistanceSquared = distanceSquared + softening * softening;
            const double scale = G * p->getMass() * sourceMass
                / (softenedDistanceSquared * std::sqrt(softenedDistanceSquared));
            return sf::Vector2f(
                static_cast<float>(dx * scale),
                static_cast<float>(dy * scale));
        };

        if(!isSplit()){
            constexpr std::size_t DenseLeafThreshold = 8;
            if(particles.size() > DenseLeafThreshold){
                // Deep leaves can hold coincident particles; keep their traversal constant-time.
                double sourceMass = mass;
                double sourceX = weightedPositionX;
                double sourceY = weightedPositionY;
                if(bounds.contains(p->getPosition())){
                    sourceMass -= p->getMass();
                    sourceX -= p->getPosition().x * p->getMass();
                    sourceY -= p->getPosition().y * p->getMass();
                }
                if(sourceMass > 0.0){
                    const sf::Vector2f sourceCenter(
                        static_cast<float>(sourceX / sourceMass),
                        static_cast<float>(sourceY / sourceMass));
                    result += addForce(sourceMass, sourceCenter);
                }
            }else{
                for(const auto* particle : particles){
                    if(particle != p){
                        result += addForce(particle->getMass(), particle->getPosition());
                    }
                }
            }
        }else{
            const double dx = centerOfMass.x - p->getPosition().x;
            const double dy = centerOfMass.y - p->getPosition().y;
            const double distanceSquared = dx * dx + dy * dy;
            const double cellSize = std::max(bounds.size.x, bounds.size.y);
            const bool containsTarget = bounds.contains(p->getPosition());
            if(particles.empty() && !containsTarget && distanceSquared > 0.0
                && cellSize * cellSize < Theta * Theta * distanceSquared){
                result += addForce(mass, centerOfMass);
            }else{
                for(const auto* particle : particles){
                    if(particle != p){
                        result += addForce(particle->getMass(), particle->getPosition());
                    }
                }
                for(auto i=0u;i<nodes.size();++i){
                    result += nodes[i]->calcForce(p,G,softening);
                }
            }
        }
        return result;
    }
    void BarnesHutTree::computeMassDistribution() noexcept{
        if(!hasParticles){
            return;
        }
        centerOfMass = sf::Vector2f();
        mass = 0.0;
        weightedPositionX = 0.0;
        weightedPositionY = 0.0;
        for(const auto* particle : particles){
            mass += particle->getMass();
            weightedPositionX += particle->getPosition().x * particle->getMass();
            weightedPositionY += particle->getPosition().y * particle->getMass();
        }
        if(isSplit()){
            for(auto i=0u;i<nodes.size();++i){
                nodes[i]->computeMassDistribution();
                mass += nodes[i]->getMass();
                weightedPositionX += nodes[i]->weightedPositionX;
                weightedPositionY += nodes[i]->weightedPositionY;
            }
        }
        if(mass != 0.0){
            centerOfMass = sf::Vector2f(
                static_cast<float>(weightedPositionX / mass),
                static_cast<float>(weightedPositionY / mass));
        }
    }
    void BarnesHutTree::setBounds(sf::FloatRect b) noexcept{
        bounds = b;
        if(isSplit()){
            float subWidth = bounds.size.x / 2.f;
            float subHeight = bounds.size.y / 2.f;
            float x = bounds.position.x;
            float y = bounds.position.y;
            nodes[0]->setBounds({{x + subWidth, y}, {subWidth, subHeight}});
            nodes[1]->setBounds({{x, y}, {subWidth, subHeight}});
            nodes[2]->setBounds({{x, y + subHeight}, {subWidth, subHeight}});
            nodes[3]->setBounds({{x + subWidth, y + subHeight}, {subWidth, subHeight}});
        }
    }
    void BarnesHutTree::render(sf::RenderWindow& win) const noexcept{
        sf::RectangleShape boundsShape(bounds.size);
        boundsShape.setPosition(bounds.position);
        int b,g,r;
        b = level > 255 ? 255: level+mass;
        g = level > 255 ? 255: level+ static_cast<int>(bounds.position.y);
        r = level > 255 ? 255: level+( static_cast<int>(bounds.position.y)+ static_cast<int>(bounds.size.y));
        if(b> 255 || b <0){b=255;}
        if(g> 255 || g <0){g=255;}
        if(r> 255 || r <0){r=255;}
        sf::Color color(r,b,g,255);
        boundsShape.setOutlineThickness(0.5);
        boundsShape.setFillColor(sf::Color::Transparent);
        boundsShape.setOutlineColor(color);
        win.draw(boundsShape);
        if(isSplit()){
            for(auto i=0u;i<nodes.size();++i){
                if(nodes[i]->getMass() != 0.0){
                    nodes[i]->render(win);
                }
            }
        }
    }
    const double& BarnesHutTree::getMass() const noexcept{
        return mass;
    }
    const sf::Vector2f& BarnesHutTree::getCenterOfMass() const noexcept{
        return centerOfMass;
    }
    BarnesHutTree::BarnesHutTree(std::size_t lvl, const sf::FloatRect& b)
    : mass(0.0)
    , particles()
    , hasParticles(false)
    , weightedPositionX(0.0)
    , weightedPositionY(0.0)
    , bounds(b)
    , level(lvl)
    , maxLevel(32)
    , maxCapacity(1)
    , centerOfMass()
    , nodes(){
        for(auto i=0u;i<nodes.size();++i){
            nodes[i] = nullptr;
        }
    }
    void BarnesHutTree::split() noexcept{
        float subWidth = bounds.size.x / 2.f;
        float subHeight = bounds.size.y / 2.f;
        float x = bounds.position.x;
        float y = bounds.position.y;
        nodes[0].reset(new BarnesHutTree((level+1), {{x + subWidth, y}, {subWidth, subHeight}}));
        nodes[1].reset(new BarnesHutTree((level+1), {{x, y}, {subWidth, subHeight}}));
        nodes[2].reset(new BarnesHutTree((level+1), {{x, y + subHeight}, {subWidth, subHeight}}));
        nodes[3].reset(new BarnesHutTree((level+1), {{x + subWidth, y + subHeight}, {subWidth, subHeight}}));
        for(auto i=0u;i<nodes.size();++i){
            nodes[i]->setMaxCapacity(maxCapacity);
            nodes[i]->setMaxLevel(maxLevel);
        }
    }
    int BarnesHutTree::getNodeIndex(Particle* p) const noexcept{
        const auto position = p->getPosition();
        if(!bounds.contains(position)){
            return -1;
        }
        const float middleX = bounds.position.x + bounds.size.x / 2.f;
        const float middleY = bounds.position.y + bounds.size.y / 2.f;
        const bool right = position.x >= middleX;
        const bool bottom = position.y >= middleY;
        if(bottom){
            return right ? 3 : 2;
        }
        return right ? 0 : 1;
    }
    BarnesHutTree& BarnesHutTree::operator[](const std::size_t index) noexcept{
        return *nodes[index].get();
    }
    const BarnesHutTree& BarnesHutTree::operator[](const std::size_t index) const noexcept{
        return *nodes[index].get();
    }
