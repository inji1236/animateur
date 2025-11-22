#include "mainwindow.h"
#include "ui_animateur.h"
#include <QSqlQuery>
#include <QMessageBox>
#include <QFileDialog>
#include <QPixmap>
#include <QSqlError>
#include <QDebug>
#include <QIntValidator>
#include <QDoubleValidator>
#include <QSqlRecord>
#include <QHeaderView>
#include <QPdfWriter>
#include <QPainter>
#include <QFileDialog>
#include <QMessageBox>
#include <QDesktopServices>
#include <QUrl>
#include <QPixmap>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QSqlRecord>
#include <QDebug>
#include <QDebug>
#include <QBuffer>
#include <QByteArray>
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QChart>



MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::animateur)
{
    ui->setupUi(this);

    // Validators
    ui->lineEdit_6->setValidator(new QIntValidator(1, 999999, this));   // ID


    ui->tableView_2->setModel(afficher());
}

MainWindow::~MainWindow()
{
    delete ui;
}



// =====================
// Ajouter un animateur
// =====================

void MainWindow::on_BtnAjoutAnimateur_clicked()
{
    QString id = ui->lineEdit_6->text().trimmed();
    QString nom = ui->lineEdit_7->text().trimmed();
    QString prenom = ui->lineEdit_8->text().trimmed();
    QString genre = ui->radioButton_2->isChecked() ? "H" : "F";
    QString specialite = ui->comboBox_10->currentText();
    QString statut = ui->comboBox_9->currentText();
    int age = ui->spinBox_12->value();
    int nbr_heure = ui->spinBox_2->value();

    // ---- Contrôles ----
    if (id.isEmpty()) { QMessageBox::warning(this, "Erreur", "Veuillez saisir un ID !"); return; }
    if (nom.isEmpty() || prenom.isEmpty()) { QMessageBox::warning(this, "Erreur", "Veuillez saisir le nom et le prénom !"); return; }
    if (specialite == "Sélectionner...") { QMessageBox::warning(this, "Erreur", "Veuillez choisir une spécialité !"); return; }
    if (statut == "Sélectionner...") { QMessageBox::warning(this, "Erreur", "Veuillez choisir un statut !"); return; }
    if (age < 18 || age > 65) { QMessageBox::warning(this, "Erreur", "L’âge doit être entre 18 et 65 !"); return; }
    if (nbr_heure <= 0) { QMessageBox::warning(this, "Erreur", "Le nombre d’heures doit être supérieur à 0 !"); return; }

    // Vérifier ID existant
    QSqlQuery checkQuery;
    checkQuery.prepare("SELECT COUNT(*) FROM GESTION_ANIMATEUR WHERE IDAN = :id");
    checkQuery.bindValue(":id", id);
    checkQuery.exec();
    checkQuery.next();

    if (checkQuery.value(0).toInt() > 0) {
        QMessageBox::warning(this, "Doublon", "Un animateur avec cet ID existe déjà !");
        return;
    }
    QPixmap pixmap = ui->labelImage->pixmap(Qt::ReturnByValue);
    QByteArray imageData;
    if (!pixmap.isNull()) {
        QBuffer buffer(&imageData);
        buffer.open(QIODevice::WriteOnly);
        pixmap.save(&buffer, "PNG");  // ou "JPG"
    }
    // --- INSERT sans SALAIRE ---
    QSqlQuery query;
    query.prepare("INSERT INTO GESTION_ANIMATEUR "
                  "(IDAN, NOM, PRENOM, GENRE, SPECIALITE, AGE, NBR_HEURE, STATUS, IMAGE) "
                  "VALUES (:id, :nom, :prenom, :genre, :specialite, :age, :nbr_heure, :statut, :image)");

    query.bindValue(":id", id);
    query.bindValue(":nom", nom);
    query.bindValue(":prenom", prenom);
    query.bindValue(":genre", genre);
    query.bindValue(":specialite", specialite);
    query.bindValue(":age", age);
    query.bindValue(":nbr_heure", nbr_heure);
    query.bindValue(":statut", statut);
    query.bindValue(":image", imageData);
    if (!query.exec()) {
        QMessageBox::critical(this, "Erreur SQL", query.lastError().text());
        return;
    }

    QMessageBox::information(this, "Succès", "Animateur ajouté !");
    ui->tableView_2->setModel(afficher());

    // RESET DES CHAMPS
    ui->lineEdit_6->clear();
    ui->lineEdit_7->clear();
    ui->lineEdit_8->clear();
    ui->radioButton_2->setChecked(false);
    ui->radioButton_3->setChecked(false);
    ui->comboBox_10->setCurrentIndex(0);
    ui->comboBox_9->setCurrentIndex(0);
    ui->spinBox_12->setValue(18);
    ui->spinBox_2->setValue(1);
    // ----- Désactiver exclusivité -----
    ui->radioButton_2->setAutoExclusive(false);
    ui->radioButton_3->setAutoExclusive(false);

    // ----- Décocher -----
    ui->radioButton_2->setChecked(false);
    ui->radioButton_3->setChecked(false);

    // ----- Réactiver exclusivité -----
    ui->radioButton_2->setAutoExclusive(true);
    ui->radioButton_3->setAutoExclusive(true);

    currentImagePath.clear();
    ui->labelImage->clear();

}


// =====================
// Supprimer un animateur
// =====================

void MainWindow::on_BtnSupprimerAnimateur_clicked()
{

    QString idd = QString::number(id);
    qDebug() << "Final Query = " << idd;

    if (QMessageBox::question(this, "Confirmation", "Supprimer cet animateur ?") != QMessageBox::Yes)
        return;

    QSqlQuery q;
    q.prepare("DELETE FROM GESTION_ANIMATEUR WHERE IDAN = :id");
    q.bindValue(":id", idd);

    if (!q.exec()) {
        QMessageBox::critical(this, "Erreur SQL", q.lastError().text());
        return;
    }

    QMessageBox::information(this, "Succès", "Animateur supprimé !");
    ui->tableView_2->setModel(afficher());

}

// =====================
// Modifier un animateur
// =====================

void MainWindow::on_BtnModifierAnimateur_clicked()
{
    QString idd = QString::number(id);

    QString nom = ui->lineEdit_7->text().trimmed();
    QString prenom = ui->lineEdit_8->text().trimmed();
    QString genre = ui->radioButton_2->isChecked() ? "H" : (ui->radioButton_3->isChecked() ? "F" : "");
    QString specialite = ui->comboBox_10->currentText();
    QString statut = ui->comboBox_9->currentText();
    int age = ui->spinBox_12->value();
    int nbr_heure = ui->spinBox_2->value();

    QStringList updates;
    QMap<QString, QVariant> params;

    // Champs texte et combo
    if (!nom.isEmpty())         { updates << "NOM=:nom"; params[":nom"] = nom; }
    if (!prenom.isEmpty())      { updates << "PRENOM=:prenom"; params[":prenom"] = prenom; }
    if (!genre.isEmpty())       { updates << "GENRE=:genre"; params[":genre"] = genre; }
    if (specialite != "Sélectionner...") { updates << "SPECIALITE=:spec"; params[":spec"] = specialite; }
    if (statut != "Sélectionner...")     { updates << "STATUS=:statut"; params[":statut"] = statut; }
    if (age > 0)                { updates << "AGE=:age"; params[":age"] = age; }
    if (nbr_heure > 0)          { updates << "NBR_HEURE=:nbr"; params[":nbr"] = nbr_heure; }

    // Image
    // --- IMAGE ---
    if (!currentImagePath.isEmpty()) {  // Si une nouvelle image a été choisie
        QPixmap pixmap(currentImagePath);
        if (!pixmap.isNull()) {
            QByteArray imageData;
            QBuffer buffer(&imageData);
            buffer.open(QIODevice::WriteOnly);
            pixmap.save(&buffer, "PNG");  // ou JPG
            updates << "IMAGE=:img";
            params[":img"] = imageData;
        }
    }


    if (updates.isEmpty()) {
        QMessageBox::warning(this, "Alerte", "Aucun champ à modifier !");
        return;
    }

    QString queryStr = "UPDATE GESTION_ANIMATEUR SET " + updates.join(", ") + " WHERE IDAN=:id";

    QSqlQuery q;
    q.prepare(queryStr);
    for (auto it = params.begin(); it != params.end(); ++it) {
        q.bindValue(it.key(), it.value());
    }
    q.bindValue(":id", idd);

    if (!q.exec()) {
        QMessageBox::critical(this, "Erreur SQL", q.lastError().text());
        return;
    }

    QMessageBox::information(this, "Succès", "Modification effectuée !");

    // --- RESET DES CHAMPS ---
    ui->lineEdit_7->clear();
    ui->lineEdit_8->clear();
    ui->comboBox_10->setCurrentIndex(0);
    ui->comboBox_9->setCurrentIndex(0);
    ui->spinBox_12->setValue(18);
    ui->spinBox_2->setValue(1);

    // --- RADIO BUTTONS ---
    ui->radioButton_2->setAutoExclusive(false);
    ui->radioButton_3->setAutoExclusive(false);
    ui->radioButton_2->setChecked(false);
    ui->radioButton_3->setChecked(false);
    ui->radioButton_2->setAutoExclusive(true);
    ui->radioButton_3->setAutoExclusive(true);

    // --- IMAGE ---
    currentImagePath.clear();
    ui->labelImage->clear();


    // --- Rafraîchir le tableau ---
    ui->tableView_2->setModel(afficher());
}






QSqlQueryModel* MainWindow::afficher()
{
    QSqlQueryModel *model = new QSqlQueryModel();
    model->setQuery("SELECT IDAN, NOM, PRENOM, GENRE, SPECIALITE, AGE, NBR_HEURE, STATUS FROM GESTION_ANIMATEUR");

    model->setHeaderData(0, Qt::Horizontal, QObject::tr("ID"));
    model->setHeaderData(1, Qt::Horizontal, QObject::tr("Nom"));
    model->setHeaderData(2, Qt::Horizontal, QObject::tr("Prénom"));
    model->setHeaderData(3, Qt::Horizontal, QObject::tr("Genre"));
    model->setHeaderData(4, Qt::Horizontal, QObject::tr("Spécialité"));
    model->setHeaderData(5, Qt::Horizontal, QObject::tr("Âge"));
    model->setHeaderData(6, Qt::Horizontal, QObject::tr("Nombre d'heures"));
    model->setHeaderData(7, Qt::Horizontal, QObject::tr("Status"));
    model->setHeaderData(8, Qt::Horizontal, QObject::tr("Salaire"));

    return model;
}

QSqlQueryModel* MainWindow::tage()
{
    QSqlQueryModel *model = new QSqlQueryModel();
    model->setQuery("SELECT IDAN, NOM, PRENOM, GENRE, SPECIALITE, AGE, NBR_HEURE, STATUS FROM GESTION_ANIMATEUR ORDER BY AGE");

    model->setHeaderData(0, Qt::Horizontal, QObject::tr("ID"));
    model->setHeaderData(1, Qt::Horizontal, QObject::tr("Nom"));
    model->setHeaderData(2, Qt::Horizontal, QObject::tr("Prénom"));
    model->setHeaderData(3, Qt::Horizontal, QObject::tr("Genre"));
    model->setHeaderData(4, Qt::Horizontal, QObject::tr("Spécialité"));
    model->setHeaderData(5, Qt::Horizontal, QObject::tr("Âge"));
    model->setHeaderData(6, Qt::Horizontal, QObject::tr("Nombre d'heures"));
    model->setHeaderData(7, Qt::Horizontal, QObject::tr("Status"));
    model->setHeaderData(8, Qt::Horizontal, QObject::tr("Salaire"));

    return model;
}

QSqlQueryModel* MainWindow::tgenre()
{
    QSqlQueryModel *model = new QSqlQueryModel();
    model->setQuery("SELECT IDAN, NOM, PRENOM, GENRE, SPECIALITE, AGE, NBR_HEURE, STATUS FROM GESTION_ANIMATEUR ORDER BY GENRE");

    model->setHeaderData(0, Qt::Horizontal, QObject::tr("ID"));
    model->setHeaderData(1, Qt::Horizontal, QObject::tr("Nom"));
    model->setHeaderData(2, Qt::Horizontal, QObject::tr("Prénom"));
    model->setHeaderData(3, Qt::Horizontal, QObject::tr("Genre"));
    model->setHeaderData(4, Qt::Horizontal, QObject::tr("Spécialité"));
    model->setHeaderData(5, Qt::Horizontal, QObject::tr("Âge"));
    model->setHeaderData(6, Qt::Horizontal, QObject::tr("Nombre d'heures"));
    model->setHeaderData(7, Qt::Horizontal, QObject::tr("Status"));
    model->setHeaderData(8, Qt::Horizontal, QObject::tr("Salaire"));

    return model;
}
// trie genre
void MainWindow::on_pushButton_clicked()
{
    ui->tableView_2->setModel(tgenre());
}
// trie par age
void MainWindow::on_pushButton_2_clicked()
{
    ui->tableView_2->setModel(tage());
}
// trie par id
void MainWindow::on_pushButton_3_clicked()
{
    ui->tableView_2->setModel(afficher());
}
// recherche
void MainWindow::on_lineEdit_5_textChanged(const QString &arg1)
{
    QSqlQueryModel *model = new QSqlQueryModel();
    QSqlQuery *query = new QSqlQuery();

    query->prepare("SELECT IDAN, NOM, PRENOM, GENRE, SPECIALITE, AGE, NBR_HEURE, STATUS "
                   "FROM GESTION_ANIMATEUR "
                   "WHERE IDAN LIKE :text OR NOM LIKE :text OR PRENOM LIKE :text");

    query->bindValue(":text", arg1 + "%");
    query->exec();

    if (query->next()) {
        model->setQuery(*query);
        ui->tableView_2->setModel(model);
    } else {
        QMessageBox::critical(this, tr("Recherche"),
                              tr("Aucun résultat trouvé !"),
                              QMessageBox::Cancel);

        ui->lineEdit_5->clear();
    }
}
// pdf
void MainWindow::on_pushButton_35_clicked()
{
    QString dir = QFileDialog::getExistingDirectory(this, tr("Choisir un dossier"),
                                                    QDir::homePath(),
                                                    QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);

    if (dir.isEmpty()) return;

    QPdfWriter pdf(dir + "/Animateurs.pdf"); //cree un PDF
    QPainter painter(&pdf);
    int i = 4000; //la position y des lignes du tableau

    // Header
    painter.drawPixmap(QRect(100,100,2500,2500), QPixmap("C:/Users/1.png"));
    painter.setPen(Qt::red);
    painter.setFont(QFont("Times New Roman", 25)); //taille 25
    painter.drawText(3000,1400,"Liste des Animateurs");
    painter.setPen(Qt::black);
    painter.setFont(QFont("Times New Roman", 15));

    // dessiner les cadres du tableau
    painter.drawRect(100,100,9400,2500);
    painter.drawRect(100,3000,9400,500);
    //les noms des colonnes
    painter.setFont(QFont("Times New Roman", 9));
    painter.drawText(300,  3300, "ID");
    painter.drawText(1200, 3300, "Nom");
    painter.drawText(2200, 3300, "Prénom");
    painter.drawText(3200, 3300, "Genre");
    painter.drawText(4200, 3300, "Spécialité");
    painter.drawText(5500, 3300, "Âge");
    painter.drawText(6300, 3300, "Nbr Heure");
    painter.drawText(7400, 3300, "Status");
    painter.drawText(8400, 3300, "Salaire");
    //le cadre qui contiendra les donnees

    painter.drawRect(100, 3000, 9400, 10700);

    // Recupere les donnees depuis la base
    QSqlQuery query;
    query.prepare("SELECT IDAN, NOM, PRENOM, GENRE, SPECIALITE, AGE, NBR_HEURE, STATUS FROM GESTION_ANIMATEUR");
    query.exec();
    //ecrire chaque linge de tableau
    while (query.next()) {
        painter.drawText(300,  i, query.value(0).toString());
        painter.drawText(1200, i, query.value(1).toString());
        painter.drawText(2200, i, query.value(2).toString());
        painter.drawText(3200, i, query.value(3).toString());
        painter.drawText(4200, i, query.value(4).toString());
        painter.drawText(5500, i, query.value(5).toString());
        painter.drawText(6300, i, query.value(6).toString());
        painter.drawText(7400, i, query.value(7).toString());
        painter.drawText(8400, i, query.value(8).toString());
        i += 500;
    }

    painter.end();

    int reponse = QMessageBox::question(this, "Générer PDF",
                                        "PDF Animateurs enregistré. Voulez-vous l’ouvrir ?",
                                        QMessageBox::Yes | QMessageBox::No);

    if (reponse == QMessageBox::Yes) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(dir + "/Animateurs.pdf"));
    }
}

void MainWindow::on_pushButton_14_clicked()
{
    ui->tableView_2->setModel(afficher());
}

void MainWindow::on_pushButton_15_clicked()
{

    int f1 = ui->f1->currentIndex();
    int f3 = ui->f3->currentIndex();
    QString f2 = ui->f2->currentText();
    QString f4 = ui->f4->currentText();
    QString queryString =
        "SELECT IDAN, NOM, PRENOM, GENRE, SPECIALITE, AGE, NBR_HEURE, STATUS  "
        "FROM GESTION_ANIMATEUR WHERE 1=1 ";

    // GENRE filter
    if (f1 == 1)       queryString += "AND GENRE = 'H' ";
    else if (f1 == 2)  queryString += "AND GENRE = 'F' ";

    // AGE filter
    if (f3 == 1)       queryString += "AND AGE > 30 ";
    else if (f3 == 2)  queryString += "AND AGE < 30 ";


    if ( f2 != "specialite")
        queryString += "AND SPECIALITE = '" + f2 + "' ";


    if ( f4 != "satuts")
        queryString += "AND STATUS = '" + f4 + "' ";


    QSqlQueryModel *model = new QSqlQueryModel();
    model->setQuery(queryString);

    ui->tableView_2->setModel(model);
}
void MainWindow::on_BtnChoisirImage_clicked()
{
    QString fileName = QFileDialog::getOpenFileName(this,
                                                    tr("Choisir une image"), "", tr("Images (*.png *.jpg *.bmp)"));

    if (!fileName.isEmpty()) {
        QPixmap pix(fileName);
        ui->labelImage->setPixmap(pix.scaled(ui->labelImage->size(),
                                                    Qt::KeepAspectRatio,
                                                    Qt::SmoothTransformation));
        currentImagePath = fileName; // stocker le chemin
    }
}

void MainWindow::on_BtnStatut_clicked()
{
    // 1) Récupérer les statistiques depuis la base
    QSqlQuery query("SELECT STATUS, COUNT(*) FROM GESTION_ANIMATEUR GROUP BY STATUS");

    QPieSeries *series = new QPieSeries();

    // Ajouter les données au diagramme
    int colorIndex = 0;
    QList<QColor> colors = { QColor(255, 165, 0), QColor(255, 105, 180), QColor(0, 0, 255) }; // orange, rose, bleu

    while (query.next()) {
        QString statut = query.value(0).toString();
        int count = query.value(1).toInt();

        QPieSlice *slice = series->append(statut, count);
        slice->setBrush(colors[colorIndex % colors.size()]); // couleur cyclique
        colorIndex++;
    }

    // 2) Créer le graphique
    QChart *chart = new QChart();
    chart->addSeries(series);
    chart->setTitle("Statistiques des animateurs par statut");

    // 3) Créer la fenêtre d'affichage
    QChartView *chartView = new QChartView(chart);
    chartView->setRenderHint(QPainter::Antialiasing);

    // 4) Afficher dans une nouvelle fenêtre indépendante
    chartView->resize(600, 400);
    chartView->show();
}


void MainWindow::on_tableView_2_activated(const QModelIndex &index)
{
    int val = ui->tableView_2->model()->data(index).toInt();
    this->id=val;
    qDebug() << "Final Query = " << val;
    // --- Calcul du salaire ---
    int row = index.row();
    QAbstractItemModel *model = ui->tableView_2->model();
    int nbrHeures = model->data(model->index(row, 6)).toInt(); // colonne NBR_HEURE
    int salaire = nbrHeures * 30;

    // --- Affichage dans un QLineEdit ---
    ui->label_salaire->setText(QString(" %1 DT").arg(salaire));

    int idSelected = ui->tableView_2->model()->data(index.siblingAtColumn(0)).toInt();

    QSqlQuery query;
    query.prepare("SELECT IMAGE FROM GESTION_ANIMATEUR WHERE IDAN=:id");
    query.bindValue(":id", idSelected);

    if (query.exec() && query.next()) {
        QByteArray imageData = query.value(0).toByteArray();
        QPixmap pix;
        pix.loadFromData(imageData);
        ui->label->setPixmap(pix.scaled(ui->label->size(),
                                                    Qt::KeepAspectRatio,
                                                    Qt::SmoothTransformation));
    }

}



