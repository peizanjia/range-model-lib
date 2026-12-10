#include <QtTest>

#include <cmath>
#include <initializer_list>

#include "rml_element.h"
#include "rml_model.h"
#include "rml_interpolated_element.h"

class TestElement : public QObject
{
    Q_OBJECT

private slots:

    void nodeCountByType();
    void typeChangeResizesNodes();
    void intersectionSweepMatchesAllPairs_data();
    void intersectionSweepMatchesAllPairs();
    void indexedNeighborsMatchAllPairs();
    void sharedLineEndpointSurvivesCoordinateScaling();
    void lineIntersectionControls();
    void collinearOverlapWithOverflowingRayLength();
    void nodeIds();
    void hasNodeId();
    void names();
    void localTransformationIsBlockDiagonal();
    void quadraticShapeFunctions();
    void quadraticTopologyUtilities();
    void linearTrussInterpolation();
    void scalarColorsUseFiniteCoordinates_data();
    void scalarColorsUseFiniteCoordinates();
};

void TestElement::intersectionSweepMatchesAllPairs_data()
{
    QTest::addColumn<int>("axis");
    QTest::newRow("xy-strip") << 0;
    QTest::newRow("yz-strip") << 1;
    QTest::newRow("zx-strip") << 2;
}

void TestElement::intersectionSweepMatchesAllPairs()
{
    QFETCH(int, axis);
    RModel model;
    QVERIFY(model.findIntersectedElements().isEmpty());
    const auto node = [&](double x, double y, double z) {
        const uint id = model.getNNodes();
        model.addNode(axis == 0 ? RNode(x,y,z) : axis == 1 ? RNode(z,x,y) : RNode(y,z,x));
        return id;
    };
    const auto line = [&](uint a, uint b) {
        RElement e(R_ELEMENT_TRUSS1);
        e.setNodeId(0,a); e.setNodeId(1,b); model.addElement(e);
    };
    // Input order deliberately differs from spatial order. Include shared nodes
    // and pairs with overlapping boxes whose segments do not intersect.
    for (int i = 39; i >= 0; --i)
    {
        const double x = i * 4.0;
        const uint a = node(x,0,0), b = node(x+2,2,0);
        line(a,b);
        line(node(x,2,0),node(x+2,0,0));
        line(b,node(x+2.5,2,0));
        line(node(x,1,0.5),node(x+2,1,0.5));
    }
    std::set<uint> expected;
    for (uint i = 0; i < model.getNElements(); ++i)
        for (uint j = i+1; j < model.getNElements(); ++j)
        {
            QList<RR3Vector> intersections;
            if (RElement::findIntersectionPoints(model.getElement(i),model.getElement(j),model.getNodes(),intersections,true))
            {
                expected.insert(i);
                expected.insert(j);
            }
        }
    QVERIFY(!expected.empty());
    QCOMPARE(model.findIntersectedElements(), QList<uint>(expected.begin(),expected.end()));
}

void TestElement::indexedNeighborsMatchAllPairs()
{
    class NeighborTestModel : public RModel
    {
    public:
        using RModel::findSurfaceNeighbors;
        using RModel::findVolumeNeighbors;
    };
    NeighborTestModel model;
    for (uint i = 0; i < 32; ++i)
        model.addNode(RNode(double(i % 3), double(i % 5), double(i % 7)));
    const auto add = [&](RElementType type, std::initializer_list<uint> ids) {
        RElement element(type);
        uint position = 0;
        for (uint id : ids)
            element.setNodeId(position++, id);
        model.addElement(element);
    };
    // Mix linear and quadratic surfaces, duplicate faces and disjoint IDs.
    add(R_ELEMENT_TRI1, {0, 1, 2});
    add(R_ELEMENT_TRI2, {0, 1, 3, 4, 5, 6});
    add(R_ELEMENT_QUAD2, {0, 1, 7, 8, 4, 9, 10, 11});
    add(R_ELEMENT_QUAD2, {0, 1, 12, 13, 14, 15, 16, 17});
    add(R_ELEMENT_TRI1, {0, 1, 2});
    add(R_ELEMENT_TRI1, {20, 21, 22});
    // A shared nonmanifold face also exercises the volume neighbor limit.
    for (uint thirdCorner = 3; thirdCorner < 10; ++thirdCorner)
        add(R_ELEMENT_TETRA1, {0, 1, 2, thirdCorner});
    add(R_ELEMENT_HEXA1, {1, 0, 2, 10, 11, 12, 13, 14});
    add(R_ELEMENT_HEXA1, {1, 0, 2, 10, 15, 16, 17, 18});

    for (bool volume : {false, true})
    {
        const auto relevant = [volume](RElementType type) {
            return volume ? R_ELEMENT_TYPE_IS_VOLUME(type) : R_ELEMENT_TYPE_IS_SURFACE(type);
        };
        const uint count = model.getNElements();
        std::vector<RUVector> expected(count);
        for (uint id = 0; id < count; ++id)
        {
            const RElement &element = model.getElement(id);
            if (!relevant(element.getType()))
                continue;
            RLimitBox box;
            element.findLimitBox(model.getNodes(), box);
            for (uint other = id + 1; other < count; ++other)
            {
                if (volume && expected[id].size() >= RElement::getNNeighbors(element.getType()))
                    break;
                const RElement &candidate = model.getElement(other);
                if (!relevant(candidate.getType())
                    || (volume && expected[other].size() >= RElement::getNNeighbors(candidate.getType())))
                    continue;
                RLimitBox candidateBox;
                candidate.findLimitBox(model.getNodes(), candidateBox);
                if (RLimitBox::areIntersecting(box, candidateBox) && element.isNeighbor(candidate))
                {
                    expected[id].push_back(other);
                    expected[other].push_back(id);
                }
            }
        }
        QVERIFY(!(volume ? expected[6] : expected[0]).empty());
        const auto actual = volume ? model.findVolumeNeighbors() : model.findSurfaceNeighbors();
        QVERIFY(actual == expected);
    }
}

void TestElement::sharedLineEndpointSurvivesCoordinateScaling()
{
    // Two actual cable-net joints. Both pairs span only nanometres in Y, so
    // scaling by the narrowest axis magnifies error at the shared endpoint.
    RModel model;
    const RNode nodes[] = {
        {-0.14583341797967075, -1.7681362078586058, -0.20593550482917955},
        {-8.562929293925172e-16, -1.7681362048891207, -0.20201779493970162},
        {-9.476472320776486e-16, -1.7681362048891203, -0.06733926497990067},
        {-0.14583352926119686, -3.536274607466562, 0.4527383944318577},
        {-1.9150304548575347e-15, -3.536274578213778, 0.4488216560121839},
        {-1.9104399963198814e-15, -3.536274578213778, 0.299214437341456}
    };
    for (const auto &node : nodes)
        model.addNode(node);
    const uint connectivity[][2] = {{0, 1}, {1, 2}, {3, 4}, {5, 4}};
    for (const auto &endpoints : connectivity)
    {
        RElement cable(R_ELEMENT_TRUSS1);
        cable.setNodeId(0, endpoints[0]);
        cable.setNodeId(1, endpoints[1]);
        model.addElement(cable);
    }
    for (const uint first : {0u, 2u})
    {
        for (const bool testOnly : {true, false})
        {
            QList<RR3Vector> hits;
            QVERIFY(!RElement::findIntersectionPoints(model.getElement(first), model.getElement(first + 1),
                                                      model.getNodes(), hits, testOnly));
            QVERIFY(!RElement::findIntersectionPoints(model.getElement(first + 1), model.getElement(first),
                                                      model.getNodes(), hits, testOnly));
            QVERIFY(hits.isEmpty());
        }
    }
    QVERIFY(model.findIntersectedElements().isEmpty());
}

void TestElement::lineIntersectionControls()
{
    const std::vector<RNode> nodes{{0.0, 0.0, 0.0}, {2.0, 0.0, 0.0}, {1.0, 0.0, 0.0},
                                   {-1.0, 0.0, 0.0}, {1.0, -1.0, 0.0}, {1.0, 1.0, 0.0}};
    RElement beam(R_ELEMENT_BEAM1);
    beam.setNodeId(0, 0);
    beam.setNodeId(1, 1);
    const struct
    {
        uint first;
        uint second;
        bool expectIntersection;
    } cases[] = {
        {4, 5, true},  // Crossing with disjoint node IDs.
        {0, 2, true},  // Same-ray overlap with a shared endpoint.
        {0, 3, false}, // Opposite rays meet at their shared endpoint.
        {1, 0, false}  // Duplicate member with no interior split point.
    };
    for (const auto &[first, second, expectIntersection] : cases)
    {
        RElement cable(R_ELEMENT_TRUSS1);
        cable.setNodeId(0, first);
        cable.setNodeId(1, second);
        QList<RR3Vector> hits;
        QCOMPARE(RElement::findIntersectionPoints(beam, cable, nodes, hits, true), expectIntersection);
        QVERIFY(hits.isEmpty());
        QCOMPARE(RElement::findIntersectionPoints(beam, cable, nodes, hits), expectIntersection);
        if (expectIntersection)
        {
            QCOMPARE(hits.size(), 1);
            QCOMPARE(hits.front()[0], 1.0);
            QCOMPARE(hits.front()[1], 0.0);
            QCOMPARE(hits.front()[2], 0.0);
        }
        else
        {
            QVERIFY(hits.isEmpty());
        }
    }
}

void TestElement::collinearOverlapWithOverflowingRayLength()
{
    const std::vector<RNode> nodes{{0.0, 0.0, 0.0}, {1.1e308, 1.1e308, 1.1e308},
                                   {5.5e307, 5.5e307, 5.5e307}};
    RElement first(R_ELEMENT_TRUSS1);
    first.setNodeId(0, 0);
    first.setNodeId(1, 1);
    RElement second(R_ELEMENT_TRUSS1);
    second.setNodeId(0, 0);
    second.setNodeId(1, 2);
    QList<RR3Vector> hits;
    QVERIFY(RElement::findIntersectionPoints(first, second, nodes, hits, true));
    QVERIFY(hits.isEmpty());
    QVERIFY(RElement::findIntersectionPoints(first, second, nodes, hits));
    QCOMPARE(hits.size(), 1);
    for (const double coordinate : hits.front())
        QVERIFY(std::abs(coordinate / 5.5e307 - 1.0) < 1.0e-12);
}

void TestElement::scalarColorsUseFiniteCoordinates_data()
{
    QTest::addColumn<double>("minimum");
    QTest::addColumn<double>("maximum");
    QTest::addColumn<double>("expected");
    QTest::newRow("constant") << -160e6 << -160e6 << 0.5;
    QTest::newRow("custom") << -200e6 << 0.0 << 0.2;
    QTest::newRow("below-range") << -80e6 << 0.0 << 0.01;
}

void TestElement::scalarColorsUseFiniteCoordinates()
{
    QFETCH(double,minimum);
    QFETCH(double,maximum);
    QFETCH(double,expected);
    const RElement triangle(R_ELEMENT_TRI1);
    RVariable stress(R_VARIABLE_STRESS_Z);
    stress.setApplyType(R_VARIABLE_APPLY_ELEMENT);
    stress.resize(1,1);
    stress.setValue(0,0,-160e6);
    stress.getVariableData().setMinMaxDisplayValue(minimum,maximum);

    std::vector<double> colors;
    triangle.findScalarNodeValues(0,stress,colors);
    QCOMPARE(colors.size(),size_t(triangle.size()));
    for (double value : colors)
    {
        QCOMPARE(value,expected);
    }

    RInterpolatedElement cut;
    cut.emplace_back(0,0.25,0.25,0.0);
    cut.findScalarNodeValues({}, {triangle}, stress, colors);
    QCOMPARE(colors.size(),size_t(1));
    QCOMPARE(colors[0],expected);
}

void TestElement::linearTrussInterpolation()
{
    const std::vector<RNode> nodes{RNode(3,4,5),RNode(5,6,7)};
    RElement element(R_ELEMENT_TRUSS1);element.setNodeId(0,0);element.setNodeId(1,1);
    RRVector values(2);values[0]=-2;values[1]=10;
    for (double t : {0.0,.25,.5,.75,1.0})
    {
        const RNode location(3+2*t,4+2*t,5+2*t);
        const double expected=-2+12*t;
        QVERIFY(std::abs(element.interpolate(nodes,location,values)-expected)<1e-14);
        RRVector distances(2);distances[0]=std::sqrt(12.0)*t;distances[1]=std::sqrt(12.0)*(1-t);
        QVERIFY(std::abs(element.interpolate(nodes,location,values,distances)-expected)<1e-14);
    }
    element.swapNodeIds(0,1);std::swap(values[0],values[1]);
    QCOMPARE(element.interpolate(nodes,nodes[1],values),10.0);
    QCOMPARE(element.interpolate(nodes,nodes[0],values),-2.0);
}

void TestElement::nodeCountByType()
{
    QCOMPARE(RElement::getNNodes(R_ELEMENT_POINT), 1u);
    QCOMPARE(RElement::getNNodes(R_ELEMENT_TRUSS1), 2u);
    QCOMPARE(RElement::getNNodes(R_ELEMENT_TRI1), 3u);
    QCOMPARE(RElement::getNNodes(R_ELEMENT_TETRA1), 4u);
}

void TestElement::typeChangeResizesNodes()
{
    RElement element(R_ELEMENT_TRI1);
    QCOMPARE(element.getType(), R_ELEMENT_TRI1);
    QCOMPARE(element.size(), 3u);

    element.setType(R_ELEMENT_TETRA1);
    QCOMPARE(element.getType(), R_ELEMENT_TETRA1);
    QCOMPARE(element.size(), 4u);
}

void TestElement::nodeIds()
{
    RElement element(R_ELEMENT_TRI1);
    element.setNodeId(0, 10);
    element.setNodeId(1, 20);
    element.setNodeId(2, 30);

    QCOMPARE(element.getNodeId(0), 10u);
    QCOMPARE(element.getNodeId(1), 20u);
    QCOMPARE(element.getNodeId(2), 30u);

    element.swapNodeIds(0, 2);
    QCOMPARE(element.getNodeId(0), 30u);
    QCOMPARE(element.getNodeId(2), 10u);
}

void TestElement::hasNodeId()
{
    RElement element(R_ELEMENT_TRUSS1);
    element.setNodeId(0, 5);
    element.setNodeId(1, 7);

    QVERIFY(element.hasNodeId(5));
    QVERIFY(element.hasNodeId(7));
    QVERIFY(!element.hasNodeId(99));
}

void TestElement::names()
{
    QCOMPARE(RElement::getName(R_ELEMENT_POINT), QString("Point"));
    QCOMPARE(RElement::getName(R_ELEMENT_TRI1), QString("Triangle1"));
}

void TestElement::quadraticShapeFunctions()
{
    struct Expected { RElementType type; uint points; uint nodes; uint dimensions; double totalWeight; };
    const Expected expected[] = {
        {R_ELEMENT_TRUSS2,3,3,1,2.0},
        {R_ELEMENT_TRI2,3,6,2,0.5},
        {R_ELEMENT_QUAD2,9,9,2,4.0}
    };
    for (const Expected &item : expected)
    {
        QCOMPARE(RElement::getNIntegrationPoints(item.type),item.points);
        double totalWeight = 0.0;
        for (uint point=0;point<item.points;point++)
        {
            const RElementShapeFunction &shape = RElement::getShapeFunction(item.type,point);
            QCOMPARE(shape.getN().size(),item.nodes);
            QCOMPARE(shape.getDN().getNRows(),item.nodes);
            QCOMPARE(shape.getDN().getNColumns(),item.dimensions);
            double partition = 0.0;
            for (uint node=0;node<item.nodes;node++) partition += shape.getN()[node];
            QVERIFY(std::fabs(partition-1.0) < 1.0e-12);
            for (uint dimension=0;dimension<item.dimensions;dimension++)
            {
                double derivativeSum = 0.0;
                for (uint node=0;node<item.nodes;node++) derivativeSum += shape.getDN()[node][dimension];
                QVERIFY(std::fabs(derivativeSum) < 1.0e-12);
            }
            totalWeight += shape.getW();
        }
        QVERIFY(std::fabs(totalWeight-item.totalWeight) < 1.0e-12);
    }
}

void TestElement::quadraticTopologyUtilities()
{
    std::vector<RNode> triangleNodes = {
        RNode(0.0,0.0,0.0),RNode(1.0,0.0,0.0),RNode(0.0,1.0,0.0),
        RNode(0.5,0.0,0.0),RNode(0.5,0.5,0.0),RNode(0.0,0.5,0.0)
    };
    RElement triangle(R_ELEMENT_TRI2);
    for (uint i=0;i<6;i++) triangle.setNodeId(i,i);
    QCOMPARE(triangle.getNEdgeElements(),3u);
    const std::vector<RElement> triangleEdges = triangle.generateEdgeElements();
    QCOMPARE(triangleEdges.size(),std::size_t(3));
    QCOMPARE(triangleEdges[0].getType(),R_ELEMENT_TRUSS2);
    QCOMPARE(triangleEdges[0].getNodeId(2),3u);
    QCOMPARE(triangle.triangulate(triangleNodes).size(),4);
    QVERIFY(triangle.nodeIsOnEdge(3,0));
    QVERIFY(!triangle.nodeIsOnEdge(3,1));
    triangle.swapNormal();
    QCOMPARE(triangle.getNodeId(4),5u);
    QCOMPARE(triangle.getNodeId(5),4u);

    std::vector<RNode> quadNodes = {
        RNode(0.0,0.0,0.0),RNode(1.0,0.0,0.0),RNode(1.0,1.0,0.0),RNode(0.0,1.0,0.0),
        RNode(0.5,0.0,0.0),RNode(1.0,0.5,0.0),RNode(0.5,1.0,0.0),RNode(0.0,0.5,0.0),
        RNode(0.5,0.5,0.0)
    };
    RElement quad(R_ELEMENT_QUAD2);
    for (uint i=0;i<9;i++) quad.setNodeId(i,i);
    QCOMPARE(quad.getNEdgeElements(),4u);
    QCOMPARE(quad.generateEdgeElements().size(),std::size_t(4));
    QCOMPARE(quad.triangulate(quadNodes).size(),8);
    QVERIFY(quad.nodeIsOnEdge(7,3));
    QVERIFY(!quad.nodeIsOnEdge(8,0));
    quad.swapNormal();
    QCOMPARE(quad.getNodeId(4),7u);
    QCOMPARE(quad.getNodeId(5),6u);
}

void TestElement::localTransformationIsBlockDiagonal()
{
    std::vector<RNode> lineNodes = {RNode(0.0,0.0,0.0),RNode(1.0,1.0,0.0)};
    RElement line(R_ELEMENT_TRUSS1);
    line.setNodeId(0,0);
    line.setNodeId(1,1);
    RRMatrix J, Rt;
    line.findJacobian(lineNodes,0,J,Rt);
    QCOMPARE(Rt.getNRows(),6u);
    QCOMPARE(Rt.getNColumns(),2u);
    for (uint node=0;node<2;node++)
    {
        double norm = 0.0;
        for (uint row=0;row<3;row++)
        {
            norm += Rt[3*node+row][node]*Rt[3*node+row][node];
            QCOMPARE(Rt[3*node+row][1-node],0.0);
        }
        QVERIFY(std::fabs(norm-1.0) < 1.0e-12);
    }

    std::vector<RNode> surfaceNodes = {
        RNode(0.0,0.0,0.0),RNode(1.0,0.0,0.0),RNode(0.0,1.0,0.0)
    };
    RElement surface(R_ELEMENT_TRI1);
    surface.setNodeId(0,0);
    surface.setNodeId(1,1);
    surface.setNodeId(2,2);
    surface.findJacobian(surfaceNodes,0,J,Rt);
    QCOMPARE(Rt.getNRows(),9u);
    QCOMPARE(Rt.getNColumns(),6u);
    for (uint node=0;node<3;node++)
    {
        double norm0 = 0.0;
        double norm1 = 0.0;
        double dot = 0.0;
        for (uint row=0;row<3;row++)
        {
            const double a = Rt[3*node+row][2*node];
            const double b = Rt[3*node+row][2*node+1];
            norm0 += a*a;
            norm1 += b*b;
            dot += a*b;
            for (uint other=0;other<3;other++)
            {
                if (other != node)
                {
                    QCOMPARE(Rt[3*node+row][2*other],0.0);
                    QCOMPARE(Rt[3*node+row][2*other+1],0.0);
                }
            }
        }
        QVERIFY(std::fabs(norm0-1.0) < 1.0e-12);
        QVERIFY(std::fabs(norm1-1.0) < 1.0e-12);
        QVERIFY(std::fabs(dot) < 1.0e-12);
    }
}

QTEST_APPLESS_MAIN(TestElement)

#include "tst_element.moc"
