#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QSpinBox>

/**
 * SettingsDialog - 设置弹窗
 *
 * 配置 DeepSeek API Key、Embedding API Key（SiliconFlow 免费）、模型选择等
 * DeepSeek 用于对话回答，SiliconFlow 用于代码向量化（RAG）
 */
class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    explicit SettingsDialog(QWidget* parent = nullptr);

    // DeepSeek 对话相关
    QString apiKey() const;
    QString model() const;
    int maxTokens() const;

    // SiliconFlow Embedding 相关
    QString embeddingApiKey() const;

    void setApiKey(const QString& key);
    void setModel(const QString& model);
    void setMaxTokens(int tokens);
    void setEmbeddingApiKey(const QString& key);

signals:
    void settingsSaved();

private slots:
    void onSaveClicked();
    void onTestConnection();

private:
    void setupUi();

    QLineEdit* m_apiKeyEdit = nullptr;
    QLineEdit* m_embeddingKeyEdit = nullptr;
    QComboBox* m_modelCombo = nullptr;
    QSpinBox* m_maxTokensSpin = nullptr;
    QLabel* m_statusLabel = nullptr;
};

#endif // SETTINGSDIALOG_H
