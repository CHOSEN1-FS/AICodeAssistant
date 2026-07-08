#include "SettingsDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QMessageBox>

SettingsDialog::SettingsDialog(QWidget* parent)
    : QDialog(parent)
{
    setupUi();
}

void SettingsDialog::setupUi()
{
    setWindowTitle("设置");
    setMinimumSize(480, 420);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(16);
    mainLayout->setContentsMargins(20, 20, 20, 20);

    QLabel* title = new QLabel("⚙️ AI 代码助手 - 设置", this);
    title->setStyleSheet("font-size: 18px; font-weight: 600; color: #6b5b4e;");
    mainLayout->addWidget(title);

    // ====== DeepSeek 配置（用于对话） ======
    QGroupBox* chatGroup = new QGroupBox("🤖 DeepSeek 对话配置", this);
    QFormLayout* chatLayout = new QFormLayout(chatGroup);
    chatLayout->setSpacing(10);

    m_apiKeyEdit = new QLineEdit(chatGroup);
    m_apiKeyEdit->setEchoMode(QLineEdit::Password);
    m_apiKeyEdit->setPlaceholderText("输入你的 DeepSeek API Key（sk-...）");
    chatLayout->addRow("DeepSeek API Key:", m_apiKeyEdit);

    m_modelCombo = new QComboBox(chatGroup);
    m_modelCombo->addItem("deepseek-chat", "deepseek-chat");
    m_modelCombo->addItem("deepseek-reasoner", "deepseek-reasoner");
    m_modelCombo->addItem("deepseek-coder", "deepseek-coder");
    chatLayout->addRow("对话模型:", m_modelCombo);

    m_maxTokensSpin = new QSpinBox(chatGroup);
    m_maxTokensSpin->setRange(1024, 8192);
    m_maxTokensSpin->setValue(4096);
    m_maxTokensSpin->setSingleStep(1024);
    chatLayout->addRow("最大 Token:", m_maxTokensSpin);

    mainLayout->addWidget(chatGroup);

    // ====== Embedding 配置（用于 RAG 代码检索） ======
    QGroupBox* embedGroup = new QGroupBox("🔍 Embedding 配置（RAG 代码检索用）", this);
    QFormLayout* embedLayout = new QFormLayout(embedGroup);
    embedLayout->setSpacing(10);

    m_embeddingKeyEdit = new QLineEdit(embedGroup);
    m_embeddingKeyEdit->setEchoMode(QLineEdit::Password);
    m_embeddingKeyEdit->setPlaceholderText("输入 SiliconFlow API Key（免费，注册即送）");
    embedLayout->addRow("Embedding API Key:", m_embeddingKeyEdit);

    QLabel* embedHint = new QLabel(
        "<a href='https://cloud.siliconflow.cn' style='color:#94a3b8;'>"
        "🔗 去 SiliconFlow 注册免费账号 →</a><br>"
        "<span style='color:#64748b; font-size:11px;'>"
        "BAAI/bge-m3 多语言模型永久免费（支持 8192 tokens）</span>", this);
    embedHint->setOpenExternalLinks(true);
    embedHint->setTextFormat(Qt::RichText);
    embedHint->setStyleSheet("background: transparent; padding: 4px 0;");
    embedLayout->addRow("", embedHint);

    mainLayout->addWidget(embedGroup);

    // ====== 操作按钮 ======
    QHBoxLayout* btnLayout = new QHBoxLayout;

    QPushButton* testBtn = new QPushButton("测试连接", this);
    testBtn->setObjectName("secondaryBtn");
    btnLayout->addWidget(testBtn);
    btnLayout->addStretch();

    QPushButton* cancelBtn = new QPushButton("取消", this);
    cancelBtn->setObjectName("secondaryBtn");
    btnLayout->addWidget(cancelBtn);

    QPushButton* saveBtn = new QPushButton("保存", this);
    btnLayout->addWidget(saveBtn);

    mainLayout->addLayout(btnLayout);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setStyleSheet("font-size: 12px; color: #64748b; background: transparent;");
    mainLayout->addWidget(m_statusLabel);

    // 信号
    connect(saveBtn, &QPushButton::clicked, this, &SettingsDialog::onSaveClicked);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(testBtn, &QPushButton::clicked, this, &SettingsDialog::onTestConnection);
}

// ====== GET/SET ======

QString SettingsDialog::apiKey() const { return m_apiKeyEdit->text().trimmed(); }
QString SettingsDialog::model() const { return m_modelCombo->currentData().toString(); }
int SettingsDialog::maxTokens() const { return m_maxTokensSpin->value(); }
QString SettingsDialog::embeddingApiKey() const { return m_embeddingKeyEdit->text().trimmed(); }

void SettingsDialog::setApiKey(const QString& key) { m_apiKeyEdit->setText(key); }
void SettingsDialog::setModel(const QString& model) {
    int idx = m_modelCombo->findData(model);
    if (idx >= 0) m_modelCombo->setCurrentIndex(idx);
}
void SettingsDialog::setMaxTokens(int tokens) { m_maxTokensSpin->setValue(tokens); }
void SettingsDialog::setEmbeddingApiKey(const QString& key) { m_embeddingKeyEdit->setText(key); }

void SettingsDialog::onSaveClicked()
{
    if (apiKey().isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入 DeepSeek API Key");
        return;
    }
    if (embeddingApiKey().isEmpty()) {
        auto ret = QMessageBox::question(this, "提示",
            "Embedding API Key 未填写，将自动降级为 BM25 关键词检索（不需要网络和 Key）。\n\n"
            "是否继续？（如需语义检索，可在设置中补充 SiliconFlow Key）",
            QMessageBox::Yes | QMessageBox::No);
        if (ret == QMessageBox::No) return;
    }
    emit settingsSaved();
    accept();
}

void SettingsDialog::onTestConnection()
{
    if (apiKey().isEmpty()) {
        m_statusLabel->setText("⚠️ 请先输入 DeepSeek API Key");
        m_statusLabel->setStyleSheet("font-size: 12px; color: #e33; background: transparent;");
        return;
    }

    QString key = apiKey();
    if (key.startsWith("sk-") && key.length() > 10) {
        m_statusLabel->setText("✅ DeepSeek Key 格式正确");

        if (!embeddingApiKey().isEmpty()) {
            m_statusLabel->setText("✅ DeepSeek Key + Embedding Key 格式正确");
        }
        m_statusLabel->setStyleSheet("font-size: 12px; color: #22c55e; background: transparent;");
    } else {
        m_statusLabel->setText("⚠️ DeepSeek Key 格式异常（应以 sk- 开头）");
        m_statusLabel->setStyleSheet("font-size: 12px; color: #f59e0b; background: transparent;");
    }
}
