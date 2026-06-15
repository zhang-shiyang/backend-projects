#pragma once

// ============================================================================
// 视图层 View
// 职责: 使用 Google ctemplate 将 Question 数据渲染为 HTML 页面
// 调用方: oj_control.hpp 中的 Control::AllQuestions / Question
// ============================================================================

#include <iostream>
#include <string>
#include <ctemplate/template.h>
#include "oj_model.hpp"

namespace ns_view
{
    using namespace ns_model;

    const std::string template_path = "./template_html/";

    class View
    {
    public:
        View() = default;
        ~View() = default;

        // 渲染题目列表页 (template: all_questions.html)
        void AllExpandHtml(const std::vector<Question> &questions, std::string *html)
        {
            std::string src_html = template_path + "all_questions.html";
            ctemplate::TemplateDictionary root("all_questions");

            // 循环填充 {{#questions_list}} 区块
            for (const auto &q : questions)
            {
                ctemplate::TemplateDictionary *sub = root.AddSectionDictionary("questions_list");
                sub->SetValue("number", q.number);
                sub->SetValue("title", q.title);
                sub->SetValue("star", q.star);
            }

            ctemplate::Template *tpl = ctemplate::Template::GetTemplate(src_html, ctemplate::DO_NOT_STRIP);
            tpl->Expand(html, &root);
        }

        // 渲染单题页 (template: one_question.html, 含 ACE 编辑器)
        void OneExpandHtml(const Question &q, std::string *html)
        {
            std::string src_html = template_path + "one_question.html";
            ctemplate::TemplateDictionary root("one_question");

            root.SetValue("number", q.number);
            root.SetValue("title", q.title);
            root.SetValue("star", q.star);
            root.SetValue("desc", q.desc);
            root.SetValue("pre_code", q.header); // 注入代码模板到编辑器

            ctemplate::Template *tpl = ctemplate::Template::GetTemplate(src_html, ctemplate::DO_NOT_STRIP);
            tpl->Expand(html, &root);
        }
    };
}
