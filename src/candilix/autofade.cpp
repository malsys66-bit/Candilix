#include "candilix/autofade.h"

#include <algorithm>
#include <cmath>

#include "control/controlobject.h"
#include "control/controlpushbutton.h"
#include "engine/channels/enginechannel.h"
#include "library/autodj/autodjprocessor.h"
#include "mixer/playermanager.h"
#include "moc_autofade.cpp"

namespace candilix {

namespace {

constexpr int kStepMillis = 20;
constexpr double kShortestSeconds = 0.5;
// More than this, and somebody has taken hold of the slider
constexpr double kTouched = 0.01;

double value(const QString& group, const char* item) {
    return ControlObject::get(ConfigKey(group, QString::fromLatin1(item)));
}

/// -1 left, 1 right, 0 not connected to the slider
double side(const QString& group) {
    const double orientation = value(group, "orientation");
    return orientation == EngineChannel::LEFT ? -1 : orientation == EngineChannel::RIGHT ? 1
                                                                                         : 0;
}

double secondsLeft(const QString& group) {
    const double speed = std::max(0.1, value(group, "rate_ratio"));
    return value(group, "duration") * (1 - value(group, "playposition")) / speed;
}

} // namespace

AutoFade::AutoFade(QObject* pParent, AutoDJProcessor* pAutomix, PlayerManagerInterface* pPlayers)
        : QObject(pParent),
          m_pAutomix(pAutomix),
          m_pOn(std::make_unique<ControlPushButton>(
                  ConfigKey("[Candilix]", "auto_fade"), true, 1.0)),
          m_slider(QStringLiteral("[Master]"), QStringLiteral("crossfader")),
          m_sliderReverse(QStringLiteral("[Mixer Profile]"), QStringLiteral("xFaderReverse")) {
    m_pOn->setButtonMode(ControlPushButton::TOGGLE);
    m_timer.setInterval(kStepMillis);
    connect(&m_timer, &QTimer::timeout, this, &AutoFade::step);
    connect(pPlayers, &PlayerManagerInterface::numberOfDecksChanged, this, &AutoFade::addDecks);
    addDecks(static_cast<int>(pPlayers->numberOfDecks()));
}

AutoFade::~AutoFade() = default;

void AutoFade::addDecks(int decks) {
    for (int i = static_cast<int>(m_decks.size()); i < decks; ++i) {
        const QString group = PlayerManager::groupForDeck(i);
        // Not "play", because that is also on while a cue point is held down
        auto pDeck = std::make_unique<ControlProxy>(group, QStringLiteral("play_latched"));
        pDeck->connectValueChanged(this, [this, group](double playing) {
            if (playing > 0) {
                // Later: Automix may be about to start this deck itself
                QTimer::singleShot(0, this, [this, group] { deckStarted(group); });
            }
        });
        m_decks.push_back(std::move(pDeck));
    }
}

double AutoFade::slider() const {
    return m_sliderReverse.toBool() ? -m_slider.get() : m_slider.get();
}

void AutoFade::moveSlider(double position) {
    m_slider.set(m_sliderReverse.toBool() ? -position : position);
}

void AutoFade::deckStarted(const QString& group) {
    if (!m_pOn->toBool() || value(group, "play_latched") <= 0) {
        return;
    }
    if (m_timer.isActive() && group == m_to) {
        return;
    }
    const auto automix = m_pAutomix->getState();
    if (automix == AutoDJProcessor::ADJ_DISABLED) {
        // Deck 1 is on the left and deck 2 on the right. If they aren't, the
        // slider goes with them, so that nothing that plays is cut off.
        const QString left = PlayerManager::groupForDeck(0);
        const QString right = PlayerManager::groupForDeck(1);
        for (const auto& [deck, orientation, position] :
                {std::tuple{left, EngineChannel::LEFT, -1.0},
                        std::tuple{right, EngineChannel::RIGHT, 1.0}}) {
            if (side(deck) == position || (group != left && group != right)) {
                continue;
            }
            if (deck != group && value(deck, "play") > 0) {
                moveSlider(position);
            }
            ControlObject::set(ConfigKey(deck, QStringLiteral("orientation")), orientation);
        }
        m_pAutomix->songStarted(group);
    }
    const double target = side(group);
    if (target == 0) {
        return;
    }
    QStringList others;
    for (const auto& pDeck : m_decks) {
        const QString other = pDeck->getKey().group;
        if (other != group && side(other) == -target && value(other, "play") > 0) {
            others.append(other);
        }
    }
    if (automix != AutoDJProcessor::ADJ_DISABLED) {
        if (automix == AutoDJProcessor::ADJ_IDLE && !others.isEmpty() && slider() != target) {
            m_pAutomix->fadeNow();
        }
        return;
    }
    m_timer.stop();
    if (others.isEmpty()) {
        moveSlider(target);
        return;
    }
    m_to = group;
    m_from = others;
    m_seconds = std::abs(m_pAutomix->getTransitionTime());
    for (const QString& other : std::as_const(m_from)) {
        m_seconds = std::min(m_seconds, secondsLeft(other));
    }
    m_seconds = std::max(kShortestSeconds, std::min(m_seconds, secondsLeft(group) / 2));
    m_begin = slider();
    m_end = target;
    m_last = m_begin;
    m_clock.start();
    m_timer.start();
}

void AutoFade::step() {
    if (std::abs(slider() - m_last) > kTouched || value(m_to, "play") <= 0 || !m_pOn->toBool() ||
            m_pAutomix->getState() != AutoDJProcessor::ADJ_DISABLED) {
        // Somebody has moved the slider or stopped the new song
        m_timer.stop();
        return;
    }
    const bool ended = std::none_of(m_from.cbegin(), m_from.cend(), [](const QString& other) {
        return value(other, "play") > 0;
    });
    const double done = ended ? 1 : std::min(1.0, m_clock.elapsed() / 1000.0 / m_seconds);
    moveSlider(m_begin + (m_end - m_begin) * done);
    m_last = slider();
    if (done >= 1) {
        finish();
    }
}

void AutoFade::finish() {
    m_timer.stop();
    bool next = true;
    for (const QString& other : std::as_const(m_from)) {
        ControlObject::set(ConfigKey(other, QStringLiteral("play")), 0);
        m_pAutomix->replaceSong(other, next);
        next = false; // one new song is enough
    }
}

} // namespace candilix
