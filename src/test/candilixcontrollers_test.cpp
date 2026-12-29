#include <gtest/gtest.h>

#include <QDir>

#include "candilix/controllermatch.h"
#include "test/mixxxtest.h"

namespace {

class CandilixControllersTest : public MixxxTest {
  protected:
    QString match(const QString& device) {
        if (m_known.isEmpty()) {
            m_known = candilix::knownControllers(getTestDir().filePath("../../res/controllers"));
        }
        const int index = candilix::findController(device, m_known);
        return index < 0 ? QString() : m_known[index].name;
    }
    QList<candilix::KnownController> m_known;
};

TEST_F(CandilixControllersTest, FindsTheLayoutByTheNameOfTheDevice) {
    EXPECT_EQ(match("DDJ-400"), "Pioneer DDJ-400");
    EXPECT_EQ(match("DDJ-400 MIDI 1"), "Pioneer DDJ-400");
    EXPECT_EQ(match("2- DDJ-FLX4"), "Pioneer DDJ-FLX4");
    EXPECT_EQ(match("PIONEER DDJ-SB2"), "Pioneer DDJ-SB2");
    EXPECT_EQ(match("DJControl Inpulse 300 MIDI 1"), "Hercules DJControl Inpulse 300");
    EXPECT_EQ(match("Mixtrack Pro FX"), "Numark Mixtrack Pro FX");
    EXPECT_EQ(match("Numark Mixtrack Platinum FX"), "Numark Mixtrack Platinum FX");
    EXPECT_GT(m_known.size(), 140);
}

TEST_F(CandilixControllersTest, NeverGuesses) {
    EXPECT_EQ(match("DDJ-SB4"), "");
    EXPECT_EQ(match("DDJ-FLX10"), "");
    EXPECT_EQ(match("USB MIDI Keyboard"), "");
    EXPECT_EQ(match("USB Audio Device"), "");
    EXPECT_EQ(match("Midi Through Port-0"), "");
    EXPECT_EQ(match("Mixtrack"), "Numark MIXTRACK");
    EXPECT_EQ(match("KeyLab 49"), "");
}

} // namespace
