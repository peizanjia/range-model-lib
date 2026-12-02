#include <QtTest>
#include <QFile>
#include <QTemporaryDir>
#include <cstring>
#include <limits>
#include <utility>
#include "rml_model.h"
#include "rml_file_io.h"

namespace {
RStructuralStaticContinuationSetup config()
{
    RStructuralStaticContinuationSetup setup;
    setup.enabled = true;
    setup.displacementScaleM = 0.12345678901234567;
    setup.arcIncrement = 0.031234567890123456;
    setup.normalizedTolerance = 7.123456789012345e-12;
    setup.acceptedIncrements = 237;
    setup.maximumCorrections = 21;
    return setup;
}
template<class T> void writeRecord(RSaveFile &file,const T &value,bool binary)
{ if (binary) RFileIO::writeBinary(file,value); else RFileIO::writeAscii(file,value,false); }
template<class T> void readRecord(RFile &file,T &value,bool binary)
{ if (binary) RFileIO::readBinary(file,value); else RFileIO::readAscii(file,value); }
template<class T> QByteArray record(const QString &path,const T &value,bool binary,RVersion version)
{
    RSaveFile out(path,binary ? RSaveFile::BINARY : RSaveFile::ASCII);
    out.setVersion(version);
    if (!out.open(QIODevice::WriteOnly)) throw RError(RError::Type::WriteFile,R_ERROR_REF,"Test output open failed.");
    writeRecord(out,value,binary);
    if (!out.commit()) throw RError(RError::Type::WriteFile,R_ERROR_REF,"Test output commit failed.");
    QFile in(path);
    if (!in.open(QIODevice::ReadOnly)) throw RError(RError::Type::ReadFile,R_ERROR_REF,"Test input open failed.");
    return in.readAll();
}
}

class TestStructuralStaticContinuationSetup : public QObject
{
    Q_OBJECT
private slots:
    void defaultsAndCopies();
    void validation();
    void persistence_data();
    void persistence();
    void legacy_data();
    void legacy();
    void malformed_data();
    void malformed();
};

void TestStructuralStaticContinuationSetup::defaultsAndCopies()
{
    RStructuralStaticContinuationSetup defaults;
    defaults.validate();
    QVERIFY(!defaults.enabled);
    QCOMPARE(defaults.displacementScaleM,1.0);
    QCOMPARE(defaults.arcIncrement,0.02);
    QCOMPARE(defaults.normalizedTolerance,5e-13);
    QCOMPARE(defaults.acceptedIncrements,150u);
    QCOMPARE(defaults.maximumCorrections,12u);
    RProblemSetup source;
    QVERIFY(source.getStructuralStaticContinuationSetup() == defaults);
    source.setStructuralStaticContinuationSetup(config());
    const RProblemSetup copied(source);
    QVERIFY(copied.getStructuralStaticContinuationSetup() == config());
    RProblemSetup assigned;
    assigned = copied;
    RProblemSetup moved(std::move(assigned));
    QVERIFY(moved.getStructuralStaticContinuationSetup() == config());
    RProblemSetup moveAssigned;
    moveAssigned = std::move(moved);
    QVERIFY(moveAssigned.getStructuralStaticContinuationSetup() == config());
    moveAssigned.getStructuralStaticContinuationSetup().enabled = false;
    QVERIFY(moveAssigned.getStructuralStaticContinuationSetup() != config());
}

void TestStructuralStaticContinuationSetup::validation()
{
    for (bool enabled : {false,true})
    {
        for (double value : {0.0,-1.0,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()})
        {
            for (int field = 0; field < 3; ++field)
            {
                auto invalid = config();
                invalid.enabled = enabled;
                if (field == 0) invalid.displacementScaleM = value;
                if (field == 1) invalid.arcIncrement = value;
                if (field == 2) invalid.normalizedTolerance = value;
                QVERIFY_EXCEPTION_THROWN(invalid.validate(),RError);
                RProblemSetup problem;
                problem.setStructuralStaticContinuationSetup(config());
                QVERIFY_EXCEPTION_THROWN(problem.setStructuralStaticContinuationSetup(invalid),RError);
                QVERIFY(problem.getStructuralStaticContinuationSetup() == config());
            }
        }
    }
    auto setup = config();
    setup.normalizedTolerance = 1.0;
    QVERIFY_EXCEPTION_THROWN(setup.validate(),RError);
    setup = config(); setup.acceptedIncrements = 0;
    QVERIFY_EXCEPTION_THROWN(setup.validate(),RError);
    setup.acceptedIncrements = 10001;
    QVERIFY_EXCEPTION_THROWN(setup.validate(),RError);
    setup = config(); setup.maximumCorrections = 0;
    QVERIFY_EXCEPTION_THROWN(setup.validate(),RError);
    setup.maximumCorrections = 1001;
    QVERIFY_EXCEPTION_THROWN(setup.validate(),RError);
    setup = config(); setup.acceptedIncrements = 10000; setup.maximumCorrections = 1000;
    setup.validate();
    setup.acceptedIncrements = 1; setup.maximumCorrections = 1;
    setup.normalizedTolerance = std::numeric_limits<double>::min();
    setup.displacementScaleM = std::numeric_limits<double>::min();
    setup.arcIncrement = std::numeric_limits<double>::max();
    setup.validate();
}

void TestStructuralStaticContinuationSetup::persistence_data()
{ QTest::addColumn<bool>("binary"); QTest::newRow("RAM") << false; QTest::newRow("RBM") << true; }

void TestStructuralStaticContinuationSetup::persistence()
{
    QFETCH(bool,binary);
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    RModel model;
    for (uint i = 0; i < 4; ++i) model.addNode(RNode(double(i),0.0,0.0));
    for (uint i = 0; i < 3; ++i)
    {
        RElement element(R_ELEMENT_TRUSS1); element.setNodeId(0,i); element.setNodeId(1,i+1);
        model.addElement(element,true,0); model.setElementPhysicalId(i,501+i);
    }
    RMaterial material(RMaterial::Solid);
    for (auto entry : {std::pair{RMaterialProperty::Density,7800.0},std::pair{RMaterialProperty::ModulusOfElasiticity,2e11}})
    {
        RMaterialProperty property(entry.first); property.add(293.15,entry.second); material.add(property);
    }
    model.getLine(0).setMaterial(material); model.getLine(0).setCrossArea(0.01);
    auto &dynamics = model.getProblemSetup().getStructuralDynamicsSetup();
    dynamics.setEnabled(true);
    dynamics.setTimeStep(0.01);
    dynamics.setNSteps(20);
    model.getTimeSolver().setInputStartTime(dynamics.getTimeStep());
    auto &truss = model.getProblemSetup().getStructuralTrussDynamicsSetup();
    truss.enabled = true;
    truss.passiveMembers = {{501,1.0}};
    RStructuralTrussActiveMember active;
    active.physicalElementId = 502; active.portId = "electrode"; active.referenceLength = 1.0;
    active.axialStiffness = 1000.0; active.coupling = 0.1; active.capacitance = 1e-8;
    truss.activeMembers = {active}; truss.cableMembers = {{503,1.0,2.0}};
    truss.bindToModel(model);
    const auto fingerprint = truss.sourceFingerprint;
    model.getProblemSetup().setStructuralStaticContinuationSetup(config());
    const auto path = dir.filePath("study." + RModel::getDefaultFileExtension(binary));
    model.write(path,false);
    RModel restored;
    restored.read(path);
    QVERIFY(restored.getProblemSetup().getStructuralStaticContinuationSetup() == config());
    const auto &actual = restored.getProblemSetup().getStructuralTrussDynamicsSetup();
    actual.validate(restored);
    QCOMPARE(actual.sourceFingerprint,fingerprint);
    QCOMPARE(actual.passiveMembers[0].physicalElementId,501u);
    QCOMPARE(actual.activeMembers[0].portId,QString("electrode"));
    QCOMPARE(actual.cableMembers[0].initialTension,2.0);
    const auto typed = dir.filePath("typed");
    record(typed,config(),binary,RModel::version);
    RFile in(typed,binary ? RFile::BINARY : RFile::ASCII);
    in.setVersion(RModel::version); QVERIFY(in.open(QIODevice::ReadOnly));
    RStructuralStaticContinuationSetup setup;
    readRecord(in,setup,binary);
    QVERIFY(setup == config());
}

void TestStructuralStaticContinuationSetup::legacy_data() { persistence_data(); }
void TestStructuralStaticContinuationSetup::legacy()
{
    QFETCH(bool,binary);
    QTemporaryDir dir; QVERIFY(dir.isValid());
    const auto path = dir.filePath("legacy");
    RProblemSetup defaults;
    const auto bytes = record(path,defaults,binary,RVersion(1,3,24));
    RProblemSetup restored;
    restored.setStructuralStaticContinuationSetup(config());
    { RFile in(path,binary ? RFile::BINARY : RFile::ASCII); in.setVersion(RVersion(1,3,24));
      QVERIFY(in.open(QIODevice::ReadOnly)); readRecord(in,restored,binary); }
    QVERIFY(restored.getStructuralStaticContinuationSetup() == RStructuralStaticContinuationSetup());
    RProblemSetup configured;
    configured.setStructuralStaticContinuationSetup(config());
    QVERIFY_EXCEPTION_THROWN(record(path,configured,binary,RVersion(1,3,24)),RError);
    QFile in(path); QVERIFY(in.open(QIODevice::ReadOnly)); QCOMPARE(in.readAll(),bytes);
}

void TestStructuralStaticContinuationSetup::malformed_data()
{
    QTest::addColumn<bool>("binary"); QTest::addColumn<int>("mutation");
    for (bool binary : {false,true}) for (int i = 0; i < 8; ++i)
        QTest::newRow(qPrintable(QString("%1-%2").arg(binary ? "RBM" : "RAM").arg(i))) << binary << i;
}
void TestStructuralStaticContinuationSetup::malformed()
{
    QFETCH(bool,binary); QFETCH(int,mutation);
    QTemporaryDir dir; QVERIFY(dir.isValid());
    const auto path = dir.filePath("malformed");
    auto bytes = record(path,config(),binary,RModel::version);
    if (binary)
    {
        const qsizetype versionOffset = sizeof(uint) + QByteArray("STATIC_CONTINUATION").size();
        const qsizetype enabledOffset = versionOffset + sizeof(uint);
        if (mutation == 0) bytes[sizeof(uint)] = 'X';
        if (mutation == 1) { const uint version = 2; std::memcpy(bytes.data()+versionOffset,&version,sizeof(version)); }
        if (mutation == 2) bytes[enabledOffset] = 2;
        if (mutation >= 3 && mutation <= 5)
        { const double invalid = mutation == 5 ? 1.0 : 0.0;
          std::memcpy(bytes.data()+enabledOffset+sizeof(bool)+sizeof(double)*(mutation-3),&invalid,sizeof(invalid)); }
        if (mutation == 6) { const uint invalid = 10001; std::memcpy(bytes.data()+enabledOffset+sizeof(bool)+3*sizeof(double),&invalid,sizeof(invalid)); }
        if (mutation == 7) bytes.chop(1);
    }
    else
    {
        auto tokens = bytes.split(' ');
        const QByteArray invalid[] = {"\"UNKNOWN_CONTINUATION\"","2","2","0","0","1","10001"};
        if (mutation < 7) tokens[mutation] = invalid[mutation];
        else tokens.removeLast();
        bytes = tokens.join(' ');
    }
    // The same malformed payload must preserve both typed and enclosing setup.
    for (bool enclosing : {false,true})
    {
        QByteArray input = bytes;
        if (enclosing)
        {
            const auto valid = record(path,config(),binary,RModel::version);
            RProblemSetup problem;
            problem.setStructuralStaticContinuationSetup(config());
            const auto whole = record(path,problem,binary,RModel::version);
            QVERIFY(whole.endsWith(valid));
            input = whole.left(whole.size()-valid.size()) + bytes;
        }
        { QFile out(path); QVERIFY(out.open(QIODevice::WriteOnly)); QCOMPARE(out.write(input),input.size()); }
        RFile in(path,binary ? RFile::BINARY : RFile::ASCII);
        in.setVersion(RModel::version); QVERIFY(in.open(QIODevice::ReadOnly));
        RProblemSetup problem;
        problem.setRestart(true);
        problem.setStructuralStaticContinuationSetup(config());
        auto setup = config();
        if (enclosing) { QVERIFY_EXCEPTION_THROWN(readRecord(in,problem,binary),RError); }
        else { QVERIFY_EXCEPTION_THROWN(readRecord(in,setup,binary),RError); }
        QVERIFY(problem.getRestart());
        QVERIFY(problem.getStructuralStaticContinuationSetup() == config());
        QVERIFY(setup == config());
    }
}

QTEST_APPLESS_MAIN(TestStructuralStaticContinuationSetup)
#include "tst_structural_static_continuation_setup.moc"
