#include <QtTest>
#include <QTemporaryDir>
#include <QFile>

#include <cmath>
#include <limits>

#include "rml_model.h"
#include "rml_file_io.h"

class TestLine : public QObject
{
    Q_OBJECT

    private slots:

        void defaultsAndCopy();
        void rejectsInvalidSection();
        void modelRoundTrip_data();
        void modelRoundTrip();
        void cadCircleValuesAndIdentity();
        void cadCircleRoundTrip_data();
        void cadCircleRoundTrip();
        void cadCircleLegacyRecord_data();
        void cadCircleLegacyRecord();
        void cadCircleRejectsMalformedRecord_data();
        void cadCircleRejectsMalformedRecord();
};

void TestLine::defaultsAndCopy()
{
    RLine line;
    QCOMPARE(line.getCrossArea(),0.0);
    QCOMPARE(line.getSecondMomentY(),0.0);
    QCOMPARE(line.getSecondMomentZ(),0.0);
    QCOMPARE(line.getTorsionalConstant(),0.0);
    QCOMPARE(line.getSectionModulusY(),0.0);
    QCOMPARE(line.getSectionModulusZ(),0.0);
    QCOMPARE(line.getTorsionalSectionModulus(),0.0);
    QCOMPARE(line.getLocalYDirection()[0],0.0);
    QCOMPARE(line.getLocalYDirection()[1],1.0);
    QCOMPARE(line.getLocalYDirection()[2],0.0);

    line.setCrossArea(0.02);
    line.setSecondMomentY(2.0e-5);
    line.setSecondMomentZ(3.0e-5);
    line.setTorsionalConstant(4.0e-5);
    line.setSectionModulusY(5.0e-4);
    line.setSectionModulusZ(6.0e-4);
    line.setTorsionalSectionModulus(7.0e-4);
    line.setLocalYDirection(RR3Vector(0.0,2.0,2.0));
    const RLine copy(line);
    QCOMPARE(copy.getCrossArea(),0.02);
    QCOMPARE(copy.getSecondMomentY(),2.0e-5);
    QCOMPARE(copy.getSecondMomentZ(),3.0e-5);
    QCOMPARE(copy.getTorsionalConstant(),4.0e-5);
    QCOMPARE(copy.getSectionModulusY(),5.0e-4);
    QCOMPARE(copy.getSectionModulusZ(),6.0e-4);
    QCOMPARE(copy.getTorsionalSectionModulus(),7.0e-4);
    QVERIFY(std::fabs(copy.getLocalYDirection().length()-1.0) < 1.0e-14);
}

void TestLine::rejectsInvalidSection()
{
    RLine line;
    QVERIFY_EXCEPTION_THROWN(line.setSecondMomentY(-1.0),RError);
    QVERIFY_EXCEPTION_THROWN(line.setSecondMomentZ(-1.0),RError);
    QVERIFY_EXCEPTION_THROWN(line.setTorsionalConstant(-1.0),RError);
    QVERIFY_EXCEPTION_THROWN(line.setSectionModulusY(-1.0),RError);
    QVERIFY_EXCEPTION_THROWN(line.setSectionModulusZ(-1.0),RError);
    QVERIFY_EXCEPTION_THROWN(line.setTorsionalSectionModulus(-1.0),RError);
    QVERIFY_EXCEPTION_THROWN(line.setLocalYDirection(RR3Vector(0.0,0.0,0.0)),RError);
}

void TestLine::modelRoundTrip_data()
{
    QTest::addColumn<bool>("binary");
    QTest::newRow("ascii") << false;
    QTest::newRow("binary") << true;
}

void TestLine::modelRoundTrip()
{
    QFETCH(bool,binary);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    RModel source;
    source.setNLines(1);
    RLine &line = source.getLine(0);
    line.setName("Frame section");
    line.setCrossArea(0.012);
    line.setSecondMomentY(1.2e-5);
    line.setSecondMomentZ(2.3e-5);
    line.setTorsionalConstant(3.4e-5);
    line.setSectionModulusY(4.5e-4);
    line.setSectionModulusZ(5.6e-4);
    line.setTorsionalSectionModulus(6.7e-4);
    line.setLocalYDirection(RR3Vector(0.0,1.0,1.0));

    const QString fileName = directory.filePath("line." + RModel::getDefaultFileExtension(binary));
    RModel restored;
    try
    {
        QCOMPARE(source.write(fileName,false),fileName);
        restored.read(fileName);
    }
    catch (const RError &error)
    {
        QFAIL(qPrintable(QString("Model round trip failed for %1: %2")
                         .arg(fileName,error.getMessage())));
    }

    QCOMPARE(restored.getNLines(),1u);
    {
        RFile input(fileName,binary ? RFile::BINARY : RFile::ASCII);
        QVERIFY(input.open(QIODevice::ReadOnly));
        RFileHeader header;
        if (binary) RFileIO::readBinary(input,header);
        else RFileIO::readAscii(input,header);
        QCOMPARE(header.getVersion().toString(),QString("1.3.25"));
    }
    const RLine &copy = restored.getLine(0);
    QCOMPARE(copy.getName(),QString("Frame section"));
    const double scalarTolerance = binary ? 1.0e-15 : 1.0e-10;
    QVERIFY(std::fabs(copy.getCrossArea()-0.012) < scalarTolerance);
    QVERIFY(std::fabs(copy.getSecondMomentY()-1.2e-5) < scalarTolerance);
    QVERIFY(std::fabs(copy.getSecondMomentZ()-2.3e-5) < scalarTolerance);
    QVERIFY(std::fabs(copy.getTorsionalConstant()-3.4e-5) < scalarTolerance);
    QVERIFY(std::fabs(copy.getSectionModulusY()-4.5e-4) < scalarTolerance);
    QVERIFY(std::fabs(copy.getSectionModulusZ()-5.6e-4) < scalarTolerance);
    QVERIFY(std::fabs(copy.getTorsionalSectionModulus()-6.7e-4) < scalarTolerance);
    const double directionTolerance = binary ? 1.0e-14 : 1.0e-6;
    QVERIFY(std::fabs(copy.getLocalYDirection()[1]-std::sqrt(0.5)) < directionTolerance);
    QVERIFY(std::fabs(copy.getLocalYDirection()[2]-std::sqrt(0.5)) < directionTolerance);
}

void TestLine::cadCircleValuesAndIdentity()
{
    RLine line;
    QVERIFY(!line.hasCadCircle());
    line.setCadCircle(RR3Vector(2.5,-4.5,0.0),0.75);
    const RLine copied(line);
    QVERIFY(copied.hasCadCircle());
    QCOMPARE(copied.getCadCircleCenter()[0],2.5);
    QCOMPARE(copied.getCadCircleCenter()[1],-4.5);
    QCOMPARE(copied.getCadCircleRadius(),0.75);
    RLine assigned;
    assigned = copied;
    QVERIFY(assigned.hasCadCircle());
    RModel model;
    model.addLine(assigned);
    const uint id = model.getLine(0).getPhysicalId();
    model.getLine(0).setName("Renamed CAD boundary");
    model.setLine(0,line);
    QCOMPARE(model.getLine(0).getPhysicalId(),id);
    QVERIFY(model.getLine(0).hasCadCircle());
    RModel modelCopy(model);
    QVERIFY(modelCopy.getLine(0).hasCadCircle());
    QCOMPARE(modelCopy.getLine(0).getPhysicalId(),id);
    model.addLine(line);
    model.removeLine(0);
    QVERIFY(model.getLine(0).hasCadCircle());
    QVERIFY(model.getLine(0).getPhysicalId() != id);

    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double infinity = std::numeric_limits<double>::infinity();
    for (double radius : {0.0,-1.0,nan,infinity})
        QVERIFY_EXCEPTION_THROWN(line.setCadCircle(RR3Vector(0,0,0),radius),RError);
    for (const RR3Vector &center : {RR3Vector(nan,0,0),RR3Vector(0,infinity,0),RR3Vector(0,0,nan),RR3Vector(0,0,1)})
        QVERIFY_EXCEPTION_THROWN(line.setCadCircle(center,1.0),RError);
    QCOMPARE(line.getCadCircleRadius(),0.75);
    line.clearCadCircle();
    QVERIFY(!line.hasCadCircle());
    QCOMPARE(line.getCadCircleRadius(),0.0);
    assigned = line;
    QVERIFY(!assigned.hasCadCircle());
}

void TestLine::cadCircleRoundTrip_data()
{
    modelRoundTrip_data();
}

void TestLine::cadCircleRoundTrip()
{
    QFETCH(bool,binary);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    RModel model;
    model.setNLines(2);
    model.setNNodes(1);
    const RR3Vector center(1.2345678901234567,-8.765432109876543,0.0);
    const double radius = 0.12345678901234567;
    model.getLine(0).setCadCircle(center,radius);
    model.setNode(0,RNode(center[0]+radius,center[1],0.0));
    const uint id = model.getLine(0).getPhysicalId();
    const QString path = directory.filePath(binary ? "circle.rbm" : "circle.ram");
    QCOMPARE(model.write(path,false),path);
    {
        RFile input(path,binary ? RFile::BINARY : RFile::ASCII);
        QVERIFY(input.open(QIODevice::ReadOnly));
        RFileHeader header;
        if (binary) RFileIO::readBinary(input,header);
        else RFileIO::readAscii(input,header);
        QCOMPARE(header.getVersion().toString(),QString("1.3.26"));
    }
    RModel restored;
    restored.read(path);
    QVERIFY(restored.getLine(0).hasCadCircle());
    QVERIFY(!restored.getLine(1).hasCadCircle());
    QCOMPARE(restored.getLine(0).getPhysicalId(),id);
    // Avoid Qt's fuzzy double comparison: CAD geometry must survive exactly.
    QVERIFY(restored.getLine(0).getCadCircleCenter()[0] == center[0]);
    QVERIFY(restored.getLine(0).getCadCircleCenter()[1] == center[1]);
    QVERIFY(restored.getLine(0).getCadCircleRadius() == radius);
    QVERIFY(restored.getNode(0).getX() == model.getNode(0).getX());
    QVERIFY(restored.getNode(0).getY() == model.getNode(0).getY());

    // Solver coordinate scaling must not mutate or erase the world CAD source.
    restored.scaleGeometry(8.0);
    QCOMPARE(restored.getLine(0).getCadCircleRadius(),radius);
    QCOMPARE(restored.getLine(0).getCadCircleCenter()[0],center[0]);
    restored.scaleGeometry(0.125);
    QCOMPARE(restored.getNode(0).getX(),model.getNode(0).getX());
    restored.translateGeometry(QSet<uint>{0},RR3Vector(10.0,0.0,0.0));
    QCOMPARE(restored.getLine(0).getCadCircleCenter()[0],center[0]);
    QVERIFY(restored.getLine(0).hasCadCircle());
}

void TestLine::cadCircleLegacyRecord_data()
{
    modelRoundTrip_data();
}

void TestLine::cadCircleLegacyRecord()
{
    QFETCH(bool,binary);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath("legacy-line");
    const QString golden = directory.filePath("legacy-layout");
    RModel model;
    model.setNLines(1);
    const RLine line(model.getLine(0));
    // Frozen pre-CAD RLine record layout, independent of the current writer.
    for (bool expected : {false,true})
    {
        RSaveFile out(expected ? golden : path,binary ? RSaveFile::BINARY : RSaveFile::ASCII);
        out.setVersion(RVersion(1,3,25));
        QVERIFY(out.open(QIODevice::WriteOnly));
        if (!expected)
        {
            if (binary) RFileIO::writeBinary(out,line);
            else RFileIO::writeAscii(out,line,false);
        }
        else if (binary)
        {
            RFileIO::writeBinary(out,static_cast<const RElementGroup &>(line));
            for (double scalar : {line.getCrossArea(),line.getSecondMomentY(),line.getSecondMomentZ(),line.getTorsionalConstant()})
                RFileIO::writeBinary(out,scalar);
            RFileIO::writeBinary(out,line.getLocalYDirection());
            for (double scalar : {line.getSectionModulusY(),line.getSectionModulusZ(),line.getTorsionalSectionModulus()})
                RFileIO::writeBinary(out,scalar);
        }
        else
        {
            RFileIO::writeAscii(out,static_cast<const RElementGroup &>(line),false);
            for (double scalar : {line.getCrossArea(),line.getSecondMomentY(),line.getSecondMomentZ(),line.getTorsionalConstant()})
            {
                RFileIO::writeAscii(out,' ',false);
                RFileIO::writeAscii(out,scalar,false);
            }
            RFileIO::writeAscii(out,' ',false);
            RFileIO::writeAscii(out,line.getLocalYDirection(),false);
            for (double scalar : {line.getSectionModulusY(),line.getSectionModulusZ(),line.getTorsionalSectionModulus()})
            {
                RFileIO::writeAscii(out,' ',false);
                RFileIO::writeAscii(out,scalar,false);
            }
        }
        QVERIFY(out.commit());
    }
    QFile actual(path), expected(golden);
    QVERIFY(actual.open(QIODevice::ReadOnly));
    QVERIFY(expected.open(QIODevice::ReadOnly));
    QCOMPARE(actual.readAll(),expected.readAll());

    RLine target;
    target.setCadCircle(RR3Vector(5,6,0),2.0);
    RFile input(path,binary ? RFile::BINARY : RFile::ASCII);
    input.setVersion(RVersion(1,3,25));
    QVERIFY(input.open(QIODevice::ReadOnly));
    if (binary) RFileIO::readBinary(input,target);
    else RFileIO::readAscii(input,target);
    QVERIFY(!target.hasCadCircle());
    QCOMPARE(target.getPhysicalId(),line.getPhysicalId());

    target.setCadCircle(RR3Vector(5,6,0),2.0);
    RSaveFile downgrade(directory.filePath("downgrade"),binary ? RSaveFile::BINARY : RSaveFile::ASCII);
    downgrade.setVersion(RVersion(1,3,25));
    QVERIFY(downgrade.open(QIODevice::WriteOnly));
    if (binary) QVERIFY_EXCEPTION_THROWN(RFileIO::writeBinary(downgrade,target),RError);
    else QVERIFY_EXCEPTION_THROWN(RFileIO::writeAscii(downgrade,target),RError);
    QCOMPARE(downgrade.pos(),qint64(0));
}

void TestLine::cadCircleRejectsMalformedRecord_data()
{
    QTest::addColumn<bool>("binary");
    QTest::addColumn<int>("mutation");
    for (bool binary : {false,true})
        for (int mutation=0;mutation<4;++mutation)
            QTest::newRow(qPrintable(QString("%1-%2").arg(binary ? "binary" : "ascii").arg(mutation))) << binary << mutation;
}

void TestLine::cadCircleRejectsMalformedRecord()
{
    QFETCH(bool,binary);
    QFETCH(int,mutation);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath("malformed");
    {
        RSaveFile out(path,binary ? RSaveFile::BINARY : RSaveFile::ASCII);
        out.setVersion(RVersion(1,3,25));
        QVERIFY(out.open(QIODevice::WriteOnly));
        // Append the new payload to the old prefix to avoid relying on setters
        // that correctly prevent invalid circles from entering memory.
        const RLine line;
        if (binary)
        {
            RFileIO::writeBinary(out,line);
            RFileIO::writeBinary(out,uint(mutation == 0 ? 2 : 1));
            if (mutation != 3)
            {
                RFileIO::writeBinary(out,RR3Vector(1,2,mutation == 1 ? 1 : 0));
                RFileIO::writeBinary(out,mutation == 2 ? -1.0 : 1.0);
            }
        }
        else
        {
            RFileIO::writeAscii(out,line,false);
            out.getTextStream() << (mutation == 0 ? " 2" : mutation == 1 ? " 1 1 2 1 1" : mutation == 2 ? " 1 1 2 0 -1" : " 1 1 2");
        }
        QVERIFY(out.commit());
    }
    RFile input(path,binary ? RFile::BINARY : RFile::ASCII);
    input.setVersion(RVersion(1,3,26));
    QVERIFY(input.open(QIODevice::ReadOnly));
    RLine target;
    if (binary) QVERIFY_EXCEPTION_THROWN(RFileIO::readBinary(input,target),RError);
    else QVERIFY_EXCEPTION_THROWN(RFileIO::readAscii(input,target),RError);
    QVERIFY(!target.hasCadCircle());
}

QTEST_APPLESS_MAIN(TestLine)

#include "tst_line.moc"
