#include <QApplication>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QDir>
#include <QProcess>
#include <QStandardPaths>
#include <QIcon>
#include <QPixmap>
#include <QTimer>
#include <QKeyEvent>
#include <QEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>
#include <QtConcurrent/QtConcurrentRun>
#include <QFutureWatcher>

class ExodusSettings : public QWidget {
    Q_OBJECT

public:
    explicit ExodusSettings(QWidget *parent = nullptr) : QWidget(parent) {
        setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
        setAttribute(Qt::WA_TranslucentBackground);
        
        setFixedSize(600, 260);

        auto *containerWidget = new QWidget(this);
        containerWidget->setObjectName("MainContainer");

        auto *rootLayout = new QVBoxLayout(this);
        rootLayout->setContentsMargins(0, 0, 0, 0);
        rootLayout->addWidget(containerWidget);

        auto *mainLayout = new QVBoxLayout(containerWidget);
        mainLayout->setContentsMargins(12, 12, 12, 12);
        mainLayout->setSpacing(8);

        auto *topLayout = new QHBoxLayout();
        
        auto *titleLabel = new QLabel("Settings:", this);
        titleLabel->setStyleSheet("font-weight: bold; font-size: 13px; color: #ffffff;");

        auto *mediaContainer = new QWidget(this);
        mediaContainer->setObjectName("MediaBox");
        auto *mediaLayout = new QHBoxLayout(mediaContainer);
        mediaLayout->setContentsMargins(10, 6, 10, 6);
        mediaLayout->setSpacing(8);

        songLabel = new QLabel("Now Playing: Nothing", mediaContainer);
        songLabel->setStyleSheet("color: #ffffff; font-weight: 500; font-size: 11px;");
        songLabel->setMaximumWidth(260);

        playPauseBtn = new QPushButton("▶", mediaContainer);
        playPauseBtn->setCursor(Qt::PointingHandCursor);
        playPauseBtn->setStyleSheet(R"(
            QPushButton {
                background-color: #222226;
                color: #ffffff;
                border: none;
                border-radius: 4px;
                padding: 2px 8px;
                font-weight: bold;
            }
            QPushButton:hover {
                background-color: #333338;
            }
        )");
        connect(playPauseBtn, &QPushButton::clicked, this, &ExodusSettings::togglePlayPause);

        mediaLayout->addWidget(songLabel, 1);
        mediaLayout->addWidget(playPauseBtn);

        topLayout->addWidget(titleLabel);
        topLayout->addWidget(mediaContainer);
        mainLayout->addLayout(topLayout);

        auto *wallpaperHeader = new QLabel("Desktop Wallpapers:", this);
        wallpaperHeader->setStyleSheet("font-weight: 600; font-size: 11px; color: #8a8a9e; margin-top: 2px;");
        mainLayout->addWidget(wallpaperHeader);

        auto *scrollArea = new QScrollArea(this);
        scrollArea->setWidgetResizable(true);
        scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);

        auto *scrollContent = new QWidget();
        scrollContent->setObjectName("ScrollContent");
        
        wallpaperLayout = new QHBoxLayout(scrollContent);
        wallpaperLayout->setContentsMargins(0, 0, 0, 0);
        wallpaperLayout->setSpacing(0);

        loadWallpapers();

        scrollContent->setLayout(wallpaperLayout);
        scrollArea->setWidget(scrollContent);
        mainLayout->addWidget(scrollArea);

        setStyleSheet(R"(
            QWidget#MainContainer {
                background-color: #0d0d11;
                border: none;
                border-radius: 12px;
            }
            QWidget#MediaBox {
                background-color: #16161e;
                border: none;
                border-radius: 6px;
            }
            QScrollArea {
                background-color: transparent;
                border: none;
            }
            QWidget#ScrollContent {
                background-color: transparent;
            }
            QPushButton[objectName="wallpaperCard"] {
                background-color: #16161e;
                border: none;
                border-radius: 0px;
                margin: 0px;
                padding: 0px;
            }
            QPushButton[objectName="wallpaperCard"]:hover {
                background-color: #222230;
            }
            QScrollBar:horizontal {
                height: 4px;
                background: #16161e;
                border-radius: 0px;
            }
            QScrollBar::handle:horizontal {
                background: #33333f;
                border-radius: 2px;
                min-width: 20px;
            }
            QScrollBar::handle:horizontal:hover {
                background: #555566;
            }
            QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
                width: 0px;
            }
        )");

        mediaProc = new QProcess(this);
        connect(mediaProc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                this, &ExodusSettings::handleMediaInfoFinished);

        auto *timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, &ExodusSettings::updateMediaInfo);
        timer->start(1500);
        updateMediaInfo();
    }

    void positionUnderWaybar(int waybarHeight = 36) {
        QScreen *screen = QGuiApplication::primaryScreen();
        if (!screen) return;

        QRect screenGeometry = screen->geometry();
        int x = screenGeometry.x() + (screenGeometry.width() - width()) / 2;
        int y = screenGeometry.y() + waybarHeight;

        move(x, y);
    }

private:
    QLabel *songLabel;
    QPushButton *playPauseBtn;
    QHBoxLayout *wallpaperLayout;
    QProcess *mediaProc;
    bool checkingStatus = true;

    void updateMediaInfo() {
        if (mediaProc->state() != QProcess::NotRunning) return;
        
        checkingStatus = true;
        mediaProc->start("playerctl", {"status"});
    }

    void handleMediaInfoFinished(int exitCode, QProcess::ExitStatus status) {
        if (exitCode != 0 || status != QProcess::NormalExit) {
            songLabel->setText("Now Playing: Stopped");
            playPauseBtn->setText("▶");
            return;
        }

        QString output = mediaProc->readAllStandardOutput().trimmed();

        if (checkingStatus) {
            playPauseBtn->setText(output == "Playing" ? "⏸" : "▶");
            checkingStatus = false;
            mediaProc->start("playerctl", {"metadata", "--format", "{{ title }} - {{ artist }}"});
        } else {
            if (output.isEmpty()) {
                songLabel->setText("Now Playing: Stopped");
            } else {
                if (output.length() > 30) output = output.left(28) + "..";
                songLabel->setText("Now Playing: " + output);
            }
        }
    }

    void togglePlayPause() {
        QProcess::startDetached("playerctl", {"play-pause"});
        playPauseBtn->setText(playPauseBtn->text() == "▶" ? "⏸" : "▶");
    }

    static QPixmap processThumbnail(const QString &fullPath, int width, int height) {
        QPixmap pix(fullPath);
        if (pix.isNull()) return QPixmap();

        QPixmap scaledPix = pix.scaled(width, height, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        QPixmap croppedPix(width, height);
        croppedPix.fill(Qt::transparent);

        QPainter painter(&croppedPix);
        painter.setRenderHint(QPainter::Antialiasing);

        int xOffset = (width - scaledPix.width()) / 2;
        int yOffset = (height - scaledPix.height()) / 2;
        painter.drawPixmap(xOffset, yOffset, scaledPix);
        
        return croppedPix;
    }

    void loadWallpapers() {
        QString wpPath = QDir::homePath() + "/Pictures/wallpaper";
        QDir dir(wpPath);

        if (!dir.exists()) dir.mkpath(wpPath);
        QStringList filters = {"*.png", "*.jpg", "*.jpeg", "*.webp"};
        QStringList files = dir.entryList(filters, QDir::Files);
        const int cardWidth = 267;
        const int cardHeight = 150;

        for (const QString &file : files) {
            QString fullPath = dir.absoluteFilePath(file);

            auto *card = new QPushButton(this);
            card->setObjectName("wallpaperCard");
            card->setFixedSize(cardWidth, cardHeight);
            card->setCursor(Qt::PointingHandCursor);

            auto watcher = new QFutureWatcher<QPixmap>(this);
            connect(watcher, &QFutureWatcher<QPixmap>::finished, this, [card, watcher, cardWidth, cardHeight]() {
                QPixmap result = watcher->result();
                if (!result.isNull()) {
                    card->setIcon(QIcon(result));
                    card->setIconSize(QSize(cardWidth, cardHeight));
                }
                watcher->deleteLater();
            });

            QFuture<QPixmap> future = QtConcurrent::run(processThumbnail, fullPath, cardWidth, cardHeight);
            watcher->setFuture(future);

            connect(card, &QPushButton::clicked, this, [this, fullPath]() {
                QString scriptPath = QDir::homePath() + "/.config/hypr/wallpaper.sh";
                QProcess::startDetached("bash", {scriptPath, fullPath});
                close();
            });

            wallpaperLayout->addWidget(card);
        }
    }

protected:
    void keyPressEvent(QKeyEvent *event) override {
        if (event->key() == Qt::Key_Escape) {
            close();
        }
    }

    bool event(QEvent *event) override {
        if (event->type() == QEvent::WindowDeactivate) {
            if (QApplication::mouseButtons() != Qt::NoButton) {
                close();
            }
        }
        return QWidget::event(event);
    }
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("exodus");
    app.setDesktopFileName("exodus");

    ExodusSettings w;
    w.positionUnderWaybar(36);
    w.show();
    return app.exec();
}

#include "main.moc"