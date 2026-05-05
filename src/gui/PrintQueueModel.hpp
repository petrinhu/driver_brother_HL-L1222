#ifndef PRINT_QUEUE_MODEL_HPP
#define PRINT_QUEUE_MODEL_HPP

#include <QAbstractListModel>
#include <vector>
#include <QString>

struct PrintJobInfo {
    QString id;
    QString name;
    QString status;
};

class PrintQueueModel : public QAbstractListModel {
    Q_OBJECT
public:
    explicit PrintQueueModel(QObject *parent = nullptr) : QAbstractListModel(parent) {}

    int rowCount(const QModelIndex &parent = QModelIndex()) const override {
        return jobs.size();
    }

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override {
        if (!index.isValid()) return QVariant();
        const auto& job = jobs[index.row()];
        if (role == Qt::DisplayRole) return job.name + " (" + job.status + ")";
        return QVariant();
    }

    void addJob(const PrintJobInfo& job) {
        beginInsertRows(QModelIndex(), jobs.size(), jobs.size());
        jobs.push_back(job);
        endInsertRows();
    }

private:
    std::vector<PrintJobInfo> jobs;
};

#endif
