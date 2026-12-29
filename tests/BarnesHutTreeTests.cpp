#include "BarnesHutTree.hpp"
#include "ParallelFor.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>

namespace{
void requireImpl(bool condition, const char* expression, int line){
    if(!condition){
        std::cerr << "Requirement failed at line " << line << ": " << expression << '\n';
        std::abort();
    }
}

#define require(condition) requireImpl((condition), #condition, __LINE__)

bool near(double actual, double expected){
    return std::abs(actual - expected) <= 1e-5 * std::max(1.0, std::abs(expected));
}
}

int main(){
    BarnesHutTree tree(sf::FloatRect({0.f, 0.f}, {100.f, 100.f}));
    tree.setMaxCapacity(1);
    tree.setMaxLevel(16);
    Particle first({10.f, 10.f}, 2.f);
    Particle second({80.f, 80.f}, 3.f);
    Particle third({90.f, 90.f}, 4.f);
    tree.insert(&first);
    tree.insert(&second);
    tree.insert(&third);
    tree.computeMassDistribution();

    require(near(tree.getMass(), 9.0));
    require(near(tree.getCenterOfMass().x, 620.0 / 9.0));
    require(near(tree.getCenterOfMass().y, 620.0 / 9.0));

    const auto forceOnFirst = tree.calcForce(&first, 1.0);
    const double dx = 600.0 / 7.0 - 10.0;
    const double dy = 600.0 / 7.0 - 10.0;
    const double distanceSquared = dx * dx + dy * dy;
    const double softenedDistanceSquared = distanceSquared + 1e-6;
    const double scale = 1.0 * 2.0 * 7.0
        / (softenedDistanceSquared * std::sqrt(softenedDistanceSquared));
    require(near(forceOnFirst.x, dx * scale));
    require(near(forceOnFirst.y, dy * scale));

    tree.clear();
    Particle coincidentFirst({20.f, 20.f}, 2.f);
    Particle coincidentSecond({20.f, 20.f}, 3.f);
    Particle separatedThird({30.f, 20.f}, 4.f);
    tree.setMaxLevel(0);
    tree.insert(&coincidentFirst);
    tree.insert(&coincidentSecond);
    tree.insert(&separatedThird);
    tree.computeMassDistribution();

    require(near(tree.getMass(), 9.0));
    require(near(tree.getCenterOfMass().x, 220.0 / 9.0));
    require(near(tree.getCenterOfMass().y, 20.0));
    const auto forceAtCoincidentPositions = tree.calcForce(&coincidentFirst, 1.0);
    const double softenedTenSquared = 100.0 + 1e-6;
    const double directScale = 1.0 * 2.0 * 4.0
        / (softenedTenSquared * std::sqrt(softenedTenSquared));
    require(near(forceAtCoincidentPositions.x, 10.0 * directScale));
    require(near(forceAtCoincidentPositions.y, 0.0));

    BarnesHutTree coincidentTree(sf::FloatRect({0.f, 0.f}, {100.f, 100.f}));
    Particle duplicateFirst({50.f, 50.f}, 2.f);
    Particle duplicateSecond({50.f, 50.f}, 3.f);
    coincidentTree.insert(&duplicateFirst);
    coincidentTree.insert(&duplicateSecond);
    coincidentTree.computeMassDistribution();
    require(near(coincidentTree.getMass(), 5.0));
    const auto forceBetweenDuplicates = coincidentTree.calcForce(&duplicateFirst, 1.0);
    require(near(forceBetweenDuplicates.x, 0.0));
    require(near(forceBetweenDuplicates.y, 0.0));

    BarnesHutTree movingTree(sf::FloatRect({-10.f, -10.f}, {120.f, 20.f}));
    movingTree.setMaxCapacity(1);
    Particle movingParticle({0.f, 0.f}, 50.f);
    Particle attractingParticle({100.f, 0.f}, 50.f);
    movingTree.insert(&movingParticle);
    movingTree.insert(&attractingParticle);
    movingTree.computeMassDistribution();
    const auto forceOnMovingParticle = movingTree.calcForce(&movingParticle, 5000.0);
    const sf::Vector2f acceleration(
        forceOnMovingParticle.x / movingParticle.getMass(),
        forceOnMovingParticle.y / movingParticle.getMass());
    movingParticle.integrate(acceleration, 1.f / 60.f);
    require(near(movingParticle.getVelocity().x, 25.0 / 60.0));
    require(near(movingParticle.getPosition().x, 25.0 / 3600.0));

    BarnesHutTree softenedTree(sf::FloatRect({0.f, 0.f}, {100.f, 100.f}));
    softenedTree.setMaxCapacity(1);
    Particle closeFirst({40.f, 50.f}, 50.f);
    Particle closeSecond({41.f, 50.f}, 50.f);
    softenedTree.insert(&closeFirst);
    softenedTree.insert(&closeSecond);
    softenedTree.computeMassDistribution();
    const auto softenedForce = softenedTree.calcForce(&closeFirst, 50.0, 20.0);
    const double closeDistanceSquared = 401.0;
    const double expectedSoftenedForce = 50.0 * 50.0 * 50.0
        / (closeDistanceSquared * std::sqrt(closeDistanceSquared));
    require(std::isfinite(softenedForce.x));
    require(std::isfinite(softenedForce.y));
    require(near(softenedForce.x, expectedSoftenedForce));
    require(softenedForce.y == 0.0f);

    BarnesHutTree collapsedTree(sf::FloatRect({0.f, 0.f}, {100.f, 100.f}));
    collapsedTree.setMaxCapacity(1);
    std::vector<Particle> collapsedParticles;
    collapsedParticles.reserve(5000);
    for(std::size_t i = 0; i < 5000; ++i){
        collapsedParticles.emplace_back(sf::Vector2f(50.f, 50.f), 10.f);
    }
    Particle outsideCluster({60.f, 50.f}, 10.f);
    for(auto& particle : collapsedParticles){
        collapsedTree.insert(&particle);
    }
    collapsedTree.insert(&outsideCluster);
    collapsedTree.computeMassDistribution();

    const double outsideDistanceSquared = 101.0;
    const double clusterForce = 1000.0
        / (outsideDistanceSquared * std::sqrt(outsideDistanceSquared));
    for(auto& particle : collapsedParticles){
        const auto netForce = collapsedTree.calcForce(&particle, 1.0, 1.0);
        require(near(netForce.x, clusterForce));
        require(near(netForce.y, 0.0));
    }

    const auto forceOnOutsideParticle = collapsedTree.calcForce(&outsideCluster, 1.0, 1.0);
    const double expectedOutsideForce = -10.0 * 50000.0 * 10.0
        / (outsideDistanceSquared * std::sqrt(outsideDistanceSquared));
    require(near(forceOnOutsideParticle.x, expectedOutsideForce));
    require(near(forceOnOutsideParticle.y, 0.0));

    ParallelFor parallelFor;
    std::vector<std::size_t> parallelResults(10000);
    std::vector<std::size_t> sequentialResults(10000);
    for(std::size_t i = 0; i < sequentialResults.size(); ++i){
        sequentialResults[i] = i * i;
    }
    parallelFor.run(parallelResults.size(), [&](std::size_t i) noexcept{
        parallelResults[i] = i * i;
    });
    require(parallelResults == sequentialResults);

    BarnesHutTree tenKTree(sf::FloatRect({0.f, 0.f}, {100.f, 100.f}));
    tenKTree.setMaxCapacity(1);
    std::vector<Particle> tenKParticles;
    tenKParticles.reserve(10000);
    for(std::size_t i = 0; i < 10000; ++i){
        const auto x = 5.f + static_cast<float>(i % 100) * 0.9f;
        const auto y = 5.f + static_cast<float>(i / 100) * 0.9f;
        tenKParticles.emplace_back(sf::Vector2f(x, y), 10.f);
    }
    for(auto& particle : tenKParticles){
        tenKTree.insert(&particle);
    }
    tenKTree.computeMassDistribution();

    std::vector<sf::Vector2f> sequentialForces(tenKParticles.size());
    std::vector<sf::Vector2f> parallelForces(tenKParticles.size());
    for(std::size_t i = 0; i < tenKParticles.size(); ++i){
        sequentialForces[i] = tenKTree.calcForce(&tenKParticles[i], 50.0, 20.0);
    }
    parallelFor.run(tenKParticles.size(), [&](std::size_t i) noexcept{
        parallelForces[i] = tenKTree.calcForce(&tenKParticles[i], 50.0, 20.0);
    });
    for(std::size_t i = 0; i < tenKParticles.size(); ++i){
        require(near(parallelForces[i].x, sequentialForces[i].x));
        require(near(parallelForces[i].y, sequentialForces[i].y));
    }
}
