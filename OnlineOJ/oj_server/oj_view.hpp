#pragma once

#include <iostream>
#include <string>
#include <ctemplate/template.h>

#include "oj_model.hpp"

namespace ns_view
{
    using namespace ns_model;

    // HTML模板目录
    const std::string template_path = "./template_html/";

    // 视图层：负责把数据渲染成网页
    class View
    {
    public:
        View() = default;
        ~View() = default;

        // 渲染题目列表页面
        void AllExpandHtml(const std::vector<Question> &questions, std::string *html)
        {
            std::string src_html = template_path + "all_questions.html"; // 列表页模板
            ctemplate::TemplateDictionary root("all_questions");         // 数据字典

            // 循环向模板注入题目数据
            for (const auto &q : questions)
            {
                ctemplate::TemplateDictionary *sub = root.AddSectionDictionary("questions_list");
                sub->SetValue("number", q.number); // 题号
                sub->SetValue("title", q.title);   // 标题
                sub->SetValue("star", q.star);     // 难度
            }

            // 渲染生成最终HTML
            ctemplate::Template *tpl = ctemplate::Template::GetTemplate(src_html, ctemplate::DO_NOT_STRIP);
            tpl->Expand(html, &root);
        }

        // 渲染单题详情页面
        void OneExpandHtml(const ns_model::Question &q, std::string *html)
        {
            std::string src_html = template_path + "one_question.html"; // 单题页模板
            ctemplate::TemplateDictionary root("one_question");         // 数据字典

            // 填充单题信息
            root.SetValue("number", q.number);
            root.SetValue("title", q.title);
            root.SetValue("star", q.star);
            root.SetValue("desc", q.desc);       // 题目描述
            root.SetValue("pre_code", q.header); // 代码模板

            // 渲染生成最终HTML
            ctemplate::Template *tpl = ctemplate::Template::GetTemplate(src_html, ctemplate::DO_NOT_STRIP);
            tpl->Expand(html, &root);
        }
    };
}