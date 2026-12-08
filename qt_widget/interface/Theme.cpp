#include "Theme.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPalette>
#include <QSettings>
#include <QStandardPaths>
#include <QStyle>
#include <QSvgRenderer>
#include <QVBoxLayout>

bool Theme::m_sombre = false;

namespace {

Couleurs couleursClaires()
{
    Couleurs c;
    c.fond    = QColor("#F2F4FB");
    c.surface = QColor("#FFFFFF");
    c.survol  = QColor("#EBEEF7");
    c.bordure = QColor("#E1E4EE");
    c.encre   = QColor("#101014");
    c.gris    = QColor("#6B6B76");
    c.bleu    = QColor("#0F3EFA");
    c.lime    = QColor("#C7EE30");
    c.vert    = QColor("#13804B");
    c.orange  = QColor("#B85E00");
    c.rouge   = QColor("#D92D20");
    return c;
}

Couleurs couleursSombres()
{
    Couleurs c;
    c.fond    = QColor("#0E0F13");
    c.surface = QColor("#17181E");
    c.survol  = QColor("#20222A");
    c.bordure = QColor("#2A2C36");
    c.encre   = QColor("#F1F2F6");
    c.gris    = QColor("#9A9CA8");
    c.bleu    = QColor("#7B93FF");
    c.lime    = QColor("#C7EE30");
    c.vert    = QColor("#47C784");
    c.orange  = QColor("#F0A445");
    c.rouge   = QColor("#FF6B5E");
    return c;
}

QString rgba(const QColor &couleur, double alpha)
{
    return QString("rgba(%1, %2, %3, %4)")
        .arg(couleur.red()).arg(couleur.green()).arg(couleur.blue()).arg(alpha);
}

// Les flèches des listes déroulantes et la coche des cases sont des images :
// la feuille de style ne sait pas recolorer un SVG, on écrit donc une copie
// colorée dans le dossier de l'application.
QString copieColoree(const QString &nom, const QColor &couleur)
{
    QFile source(":/icones/" + nom + ".svg");
    if (!source.open(QIODevice::ReadOnly))
        return QString();
    QString svg = QString::fromUtf8(source.readAll());
    svg.replace("currentColor", couleur.name());

    const QString dossier = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/theme";
    QDir().mkpath(dossier);
    const QString chemin = dossier + "/" + nom + "-" + couleur.name().mid(1) + ".svg";
    QFile sortie(chemin);
    if (sortie.open(QIODevice::WriteOnly))
        sortie.write(svg.toUtf8());
    return chemin;
}

} // namespace

const Couleurs &Theme::couleurs()
{
    static const Couleurs claires = couleursClaires();
    static const Couleurs sombres = couleursSombres();
    return m_sombre ? sombres : claires;
}

bool Theme::estSombre()
{
    return m_sombre;
}

void Theme::charger(QApplication &app)
{
    QFontDatabase::addApplicationFont(":/polices/Outfit.ttf");
    QFontDatabase::addApplicationFont(":/polices/Outfit-Medium.ttf");
    QFontDatabase::addApplicationFont(":/polices/Outfit-SemiBold.ttf");

    QFont police("Outfit");
    police.setPixelSize(14);
    police.setHintingPreference(QFont::PreferVerticalHinting);
    app.setFont(police);

    QSettings reglages;
    m_sombre = reglages.value("theme/sombre", false).toBool();
    appliquer(app);
}

void Theme::basculer(QApplication &app)
{
    m_sombre = !m_sombre;
    QSettings reglages;
    reglages.setValue("theme/sombre", m_sombre);
    appliquer(app);
}

void Theme::appliquer(QApplication &app)
{
    const Couleurs &c = couleurs();

    // La palette sert aux widgets que la feuille de style ne couvre pas
    // (menus contextuels, calendrier, sélection de texte).
    QPalette palette;
    palette.setColor(QPalette::Window, c.fond);
    palette.setColor(QPalette::Base, c.surface);
    palette.setColor(QPalette::AlternateBase, c.survol);
    palette.setColor(QPalette::Text, c.encre);
    palette.setColor(QPalette::WindowText, c.encre);
    palette.setColor(QPalette::ButtonText, c.encre);
    palette.setColor(QPalette::Button, c.surface);
    palette.setColor(QPalette::Highlight, c.bleu);
    palette.setColor(QPalette::HighlightedText, QColor("#FFFFFF"));
    palette.setColor(QPalette::PlaceholderText, c.gris);
    palette.setColor(QPalette::ToolTipBase, c.encre);
    palette.setColor(QPalette::ToolTipText, c.fond);
    palette.setColor(QPalette::Disabled, QPalette::Text, c.gris);
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, c.gris);
    app.setPalette(palette);

    app.setStyleSheet(feuilleDeStyle(c));
}

QIcon Theme::icone(const QString &nom, const QColor &couleur)
{
    QFile fichier(":/icones/" + nom + ".svg");
    if (!fichier.open(QIODevice::ReadOnly))
        return QIcon();
    QString svg = QString::fromUtf8(fichier.readAll());
    svg.replace("currentColor", couleur.name());

    QSvgRenderer rendu(svg.toUtf8());
    QPixmap image(48, 48);
    image.fill(Qt::transparent);
    QPainter peintre(&image);
    rendu.render(&peintre);
    peintre.end();
    image.setDevicePixelRatio(2.0);
    return QIcon(image);
}

QIcon Theme::pastille(const QColor &couleur)
{
    QPixmap image(24, 24);
    image.fill(Qt::transparent);
    QPainter peintre(&image);
    peintre.setRenderHint(QPainter::Antialiasing);
    peintre.setPen(Qt::NoPen);
    peintre.setBrush(couleur);
    peintre.drawEllipse(QRectF(4, 4, 16, 16));
    peintre.end();
    image.setDevicePixelRatio(2.0);
    return QIcon(image);
}

QLabel *Theme::titre(const QString &texte, QWidget *parent)
{
    auto *label = new QLabel(texte, parent);
    label->setProperty("role", "titre");
    QFont police("Outfit SemiBold");
    police.setPixelSize(28);
    police.setLetterSpacing(QFont::PercentageSpacing, 97);
    label->setFont(police);
    return label;
}

QLabel *Theme::texte(const QString &texte, const char *role, QWidget *parent)
{
    auto *label = new QLabel(texte, parent);
    label->setProperty("role", role);
    return label;
}

// Étiquette d'un champ de formulaire, centrée sur la hauteur du champ
QLabel *Theme::etiquetteChamp(const QString &texte, QWidget *parent)
{
    auto *label = Theme::texte(texte, "etiquette", parent);
    label->setMinimumHeight(36);
    label->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    return label;
}

void Theme::changerRole(QWidget *widget, const char *role)
{
    widget->setProperty("role", role);
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
}

QWidget *Theme::enTete(const QString &titre, const QString &phrase, QWidget *action, QWidget *parent)
{
    auto *bloc = new QWidget(parent);
    auto *textes = new QVBoxLayout;
    textes->setSpacing(4);
    textes->addWidget(Theme::titre(titre, bloc));
    auto *sousTitre = Theme::texte(phrase, "sousTitre", bloc);
    sousTitre->setWordWrap(true);
    textes->addWidget(sousTitre);

    auto *ligne = new QHBoxLayout(bloc);
    ligne->setContentsMargins(0, 0, 0, 0);
    ligne->addLayout(textes, 1);
    if (action)
        ligne->addWidget(action, 0, Qt::AlignBottom);
    return bloc;
}

QString Theme::feuilleDeStyle(const Couleurs &c)
{
    QString qss = R"(
* { outline: none; }
QWidget { color: @encre; font-family: "Outfit"; font-size: 14px; }
QMainWindow, QDialog, QMessageBox { background: @fond; }
QStackedWidget > QWidget, QScrollArea, QScrollArea > QWidget > QWidget { background: @fond; }

/* Barre latérale */
QWidget#barreLaterale { background: @surface; border-right: 1px solid @bordure; }
QLabel#marque { font-family: "Outfit SemiBold"; font-size: 21px; color: @encre; }
QLabel#marqueSous { color: @gris; font-size: 12px; }
QPushButton[role="nav"] {
    text-align: left; padding: 10px 12px; border: none; border-radius: 9px;
    background: transparent; color: @gris; font-family: "Outfit Medium"; font-size: 14px;
}
QPushButton[role="nav"]:hover { background: @survol; color: @encre; }
QPushButton[role="nav"]:checked { background: @bleuPale; color: @bleu; }
QPushButton[role="discret"] {
    text-align: left; padding: 9px 12px; border: none; border-radius: 9px;
    background: transparent; color: @gris; font-size: 13px;
}
QPushButton[role="discret"]:hover { background: @survol; color: @encre; }
QPushButton[role="discretDanger"] {
    text-align: left; padding: 9px 12px; border: none; border-radius: 9px;
    background: transparent; color: @gris; font-size: 13px;
}
QPushButton[role="discretDanger"]:hover { background: @rougePale; color: @rouge; }

/* Textes */
QLabel[role="titre"] { color: @encre; font-family: "Outfit SemiBold"; font-size: 28px; }
QLabel[role="sousTitre"] { color: @gris; font-size: 14px; }
QLabel[role="etiquette"] { color: @gris; font-family: "Outfit Medium"; font-size: 13px; }
QLabel[role="section"] { color: @encre; font-family: "Outfit SemiBold"; font-size: 16px; }
QLabel[role="chiffre"] { color: @encre; font-family: "Outfit SemiBold"; font-size: 26px; }
QLabel[role="chiffreGeant"] { color: #101014; font-family: "Outfit SemiBold"; font-size: 44px; }
QLabel[role="surLime"] { color: #101014; font-family: "Outfit Medium"; font-size: 13px; }
QLabel[role="positif"] { color: @vert; font-family: "Outfit Medium"; }
QLabel[role="etiquetteForte"] { color: @encre; font-family: "Outfit Medium"; font-size: 14px; }
QLabel[role="chiffreAlerte"] { color: @rouge; font-family: "Outfit SemiBold"; font-size: 26px; }
QLabel[role="alerte"] { color: @rouge; }
QLabel[role="vide"] { color: @gris; font-size: 14px; padding: 18px 0; }

/* Cartes */
QFrame[role="carte"] { background: @surface; border: 1px solid @bordure; border-radius: 14px; }
QFrame[role="carteLime"] { background: @lime; border: none; border-radius: 14px; }
QFrame[role="separateur"] { background: @bordure; border: none; max-height: 1px; min-height: 1px; }

/* Boutons */
QPushButton {
    background: @surface; color: @encre; border: 1px solid @bordure; border-radius: 9px;
    padding: 8px 14px; font-family: "Outfit Medium"; font-size: 13px; min-height: 18px;
}
QPushButton:hover { border-color: @gris; background: @survol; }
QPushButton:pressed { background: @bordure; }
QPushButton:disabled { color: @grisPale; border-color: @bordure; background: @surface; }
QPushButton[role="primaire"] { background: @encre; color: @fond; border: 1px solid @encre; padding: 9px 16px; }
QPushButton[role="primaire"]:hover { background: @bleu; border-color: @bleu; color: #FFFFFF; }
QPushButton[role="primaire"]:disabled { background: @bordure; border-color: @bordure; color: @gris; }
QPushButton[role="danger"] { color: @rouge; border-color: @rougeBord; }
QPushButton[role="danger"]:hover { background: @rougePale; border-color: @rouge; }
QPushButton[role="danger"]:disabled { color: @grisPale; border-color: @bordure; background: @surface; }
QPushButton[role="segment"] {
    border-radius: 0px; padding: 7px 14px; background: @surface; color: @gris; margin: 0px;
}
QPushButton[role="segment"]:checked { background: @encre; color: @fond; border-color: @encre; }
QPushButton[role="segment"][position="debut"] { border-top-left-radius: 9px; border-bottom-left-radius: 9px; }
QPushButton[role="segment"][position="fin"] { border-top-right-radius: 9px; border-bottom-right-radius: 9px; }
QToolButton { background: transparent; border: none; border-radius: 7px; padding: 5px; }
QToolButton:hover { background: @survol; }
QToolButton:disabled { background: transparent; }

/* Champs */
QLineEdit, QComboBox, QDateEdit, QDoubleSpinBox, QSpinBox {
    background: @surface; border: 1px solid @bordure; border-radius: 9px;
    padding: 0px 10px; min-height: 34px; selection-background-color: @bleu; selection-color: #FFFFFF;
}
QLineEdit:hover, QComboBox:hover, QDateEdit:hover, QDoubleSpinBox:hover { border-color: @gris; }
QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QDoubleSpinBox:focus { border: 1px solid @bleu; }
QComboBox::drop-down, QDateEdit::drop-down { border: none; width: 28px; }
QComboBox::down-arrow, QDateEdit::down-arrow { image: url(@fleche); width: 14px; height: 14px; }
QDoubleSpinBox#champMontant { font-family: "Outfit SemiBold"; font-size: 22px; min-height: 48px; }
QDoubleSpinBox::up-button, QDoubleSpinBox::down-button, QSpinBox::up-button, QSpinBox::down-button { width: 0px; border: none; }
QComboBox QAbstractItemView {
    background: @surface; border: 1px solid @bordure; border-radius: 8px; padding: 4px;
    selection-background-color: @bleuPale; selection-color: @encre; outline: none;
}
QCheckBox { spacing: 8px; }
QCheckBox::indicator, QListWidget::indicator { width: 16px; height: 16px; border: 1px solid @gris; border-radius: 5px; background: @surface; }
QCheckBox::indicator:checked, QListWidget::indicator:checked { background: @bleu; border-color: @bleu; image: url(@coche); }

/* Tableaux et listes */
QTableWidget, QTableView, QListWidget {
    background: @surface; border: 1px solid @bordure; border-radius: 12px;
    gridline-color: transparent; selection-background-color: @bleuPale; selection-color: @encre;
}
QTableView::item { padding: 0px 10px; border-bottom: 1px solid @bordureDouce; }
QTableView::item:selected { background: @bleuPale; color: @encre; }
QTableView::item:hover { background: @survol; }
QListWidget { padding: 4px; }
QListWidget::item { padding: 6px 6px; border-radius: 6px; }
QListWidget::item:hover { background: @survol; }
QListWidget::item:selected { background: @bleuPale; color: @encre; }
QHeaderView { background: transparent; }
QHeaderView::section {
    background: @surface; color: @gris; border: none; border-bottom: 1px solid @bordure;
    padding: 10px 10px; font-family: "Outfit Medium"; font-size: 12px; text-align: left;
}
QHeaderView::section:first { border-top-left-radius: 12px; }
QHeaderView::section:last { border-top-right-radius: 12px; }
QTableCornerButton::section { background: @surface; border: none; }

/* Barres de progression : la couleur dit l'état du budget */
QProgressBar { background: @survol; border: none; border-radius: 4px; max-height: 8px; min-height: 8px; text-align: center; color: transparent; }
QProgressBar::chunk { background: @bleu; border-radius: 4px; }
QProgressBar[etat="proche"]::chunk { background: @orange; }
QProgressBar[etat="depasse"]::chunk { background: @rouge; }

/* Défilement */
QScrollArea { border: none; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar::handle:vertical { background: @bordure; border-radius: 3px; min-height: 30px; }
QScrollBar::handle:vertical:hover { background: @gris; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
QScrollBar::handle:horizontal { background: @bordure; border-radius: 3px; min-width: 30px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

QGroupBox { border: 1px solid @bordure; border-radius: 12px; margin-top: 14px; padding: 14px 12px 10px 12px; background: @surface; font-family: "Outfit Medium"; }
QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 4px; color: @gris; }
QLabel#bulle { background: @encre; color: @fond; border-radius: 10px; padding: 10px 16px; font-family: "Outfit Medium"; font-size: 13px; }
QToolTip { background: @encre; color: @fond; border: none; padding: 6px 8px; border-radius: 6px; }
QCalendarWidget QWidget { alternate-background-color: @survol; }
QCalendarWidget QToolButton { color: @encre; font-family: "Outfit Medium"; padding: 4px 8px; }
QCalendarWidget QAbstractItemView:enabled { selection-background-color: @bleu; selection-color: #FFFFFF; }
QMenu { background: @surface; border: 1px solid @bordure; padding: 4px; border-radius: 8px; }
QMenu::item { padding: 6px 18px; border-radius: 6px; }
QMenu::item:selected { background: @bleuPale; }
)";

    QColor grisPale = c.gris;
    grisPale.setAlphaF(0.55);
    const QColor bordureDouce = m_sombre ? c.bordure.darker(115) : c.bordure.lighter(104);

    // Les noms les plus longs d'abord, pour que @bleu ne mange pas @bleuPale
    qss.replace("@bleuPale", rgba(c.bleu, m_sombre ? 0.18 : 0.10));
    qss.replace("@rougePale", rgba(c.rouge, m_sombre ? 0.16 : 0.08));
    qss.replace("@rougeBord", rgba(c.rouge, 0.45));
    qss.replace("@grisPale", rgba(grisPale, grisPale.alphaF()));
    qss.replace("@bordureDouce", bordureDouce.name());
    qss.replace("@fleche", copieColoree("descendre", c.gris));
    qss.replace("@coche", copieColoree("coche", QColor("#FFFFFF")));
    qss.replace("@surface", c.surface.name());
    qss.replace("@survol", c.survol.name());
    qss.replace("@bordure", c.bordure.name());
    qss.replace("@fond", c.fond.name());
    qss.replace("@encre", c.encre.name());
    qss.replace("@gris", c.gris.name());
    qss.replace("@bleu", c.bleu.name());
    qss.replace("@lime", c.lime.name());
    qss.replace("@vert", c.vert.name());
    qss.replace("@orange", c.orange.name());
    qss.replace("@rouge", c.rouge.name());
    return qss;
}
