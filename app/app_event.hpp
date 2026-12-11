#pragma once

#include <QString>
#include <QtGlobal>

// App-layer event DTO. Real events only ever come from a real provider;
// test events are always labeled (isTest=true, source="test") and are
// never presented as real TikTok activity.
struct AppEvent {
    QString type;        // chat, follow, gift, like, join, subscribe, share
    QString source;      // official, community, test
    QString user;        // username (may be empty for aggregate likes)
    QString displayName;
    QString message;     // chat text
    QString giftName;
    int giftCount = 0;
    int coins = 0;
    int likeCount = 0;
    int viewerCount = 0;       // only when a real provider reports a real value
    bool isTest = false;
    qint64 timestampMs = 0;
    quint64 sequence = 0; // assigned by AppController, monotonically increasing
};
