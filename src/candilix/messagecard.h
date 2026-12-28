#pragma once

#include <QImage>
#include <QList>
#include <QString>
#include <vector>

class QPainter;

namespace candilix {

enum class Occasion {
    Venue = 0,
    Birthday,
    Engagement,
    Wedding,
    Anniversary,
    NewYear,
    Party,
    Picture, // the user's own
    Last = Picture,
};

QString occasionName(Occasion occasion);
/// A text to start with
QString occasionText(Occasion occasion);

/// A text for the audience on a background that suits the occasion
struct Message {
    Occasion occasion = Occasion::Venue;
    QString headline;
    QString line;
    QString picture;
    bool betweenSongs = true;
    bool operator==(const Message&) const = default;
};

QList<Message> messagesFromJson(const QString& json);
QString messagesToJson(const QList<Message>& messages);

/// Draws messages. Keeps the finished background and text, and only draws what
/// moves (confetti, petals, sparks) each time.
class MessageCard {
  public:
    void draw(QPainter* pPainter, const QRect& rect, const Message& message, double seconds);

    /// Makes the still part now, so that it doesn't take time later
    void prepare(const Message& message, const QSize& size);

  private:
    struct Finished {
        Message message;
        QSize size;
        QImage image;
    };
    const QImage& finished(const Message& message, const QSize& size);
    std::vector<Finished> m_finished; // the newest last
};

} // namespace candilix
