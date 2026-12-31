#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <memory>
#include <vector>

#include "control/controlproxy.h"

class AutoDJProcessor;
class ControlPushButton;
class PlayerManagerInterface;

namespace candilix {

/// The slider follows the deck that is started. If a deck on the other side is
/// playing, its song is faded out, taken off the deck, and the next song from
/// the Automix list is loaded there. While Automix is on, it does the fade.
class AutoFade : public QObject {
    Q_OBJECT
  public:
    AutoFade(QObject* pParent, AutoDJProcessor* pAutomix, PlayerManagerInterface* pPlayers);
    ~AutoFade() override;

  private:
    void addDecks(int decks);
    void deckStarted(const QString& group);
    void step();
    void finish();
    double slider() const;
    void moveSlider(double position);

    AutoDJProcessor* const m_pAutomix;
    std::unique_ptr<ControlPushButton> m_pOn;
    std::vector<std::unique_ptr<ControlProxy>> m_decks;
    ControlProxy m_slider;
    ControlProxy m_sliderReverse;
    QTimer m_timer;
    QElapsedTimer m_clock;
    QString m_to;
    QStringList m_from;
    double m_begin{0};
    double m_end{0};
    double m_last{0};
    double m_seconds{0};
};

} // namespace candilix
