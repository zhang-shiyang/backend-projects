#pragma once

#include <iostream>
#include <string>
#include <ctemplate/template.h> // ctemplate模板库: 用于渲染HTML页面

//#include "oj_model.hpp"
#include"oj_model2.hpp"

namespace ns_view
{
    using namespace ns_model;

    // HTML模版文件所在目录
    const std::string template_path = "./template_html/";

    // 视图层: 负责将数据渲染成HTML页面
    class View
    {
    public:
        View() {}
        ~View() {}
    public:
        // 渲染所有题目列表HTML      html: 出参
        void AllExpandHtml(const std::vector<ns_model::Question> &questions, std::string *html)
        {
            // 题目编号 题目标题 题目难度
            // 1. 拼接模板文件路径
            std::string src_html = template_path + "all_questions.html";
            // 2. 创建模板数据字典
            ctemplate::TemplateDictionary root("all_questions");
            for (const auto &q : questions)
            {
                // 循环添加每道题的数据
                ctemplate::TemplateDictionary *sub = root.AddSectionDictionary("questions_list");
                sub->SetValue("number", q.number); // 题目编号
                sub->SetValue("title", q.title);   // 题目标题
                sub->SetValue("star", q.star);     // 题目难度
            }
            // 3. 加载HTML模板
            ctemplate::Template *tpl = ctemplate::Template::GetTemplate(src_html, ctemplate::DO_NOT_STRIP); // 保留原始格式
            // 4. 渲染生成最终HTML
            tpl->Expand(html, &root);
        }
        // 渲染单道题目详情页面
        void OneExpandHtml(const ns_model::Question &q, std::string *html)
        {
            // 1. 拼接模板文件路径
            std::string src_html = template_path + "one_question.html";
            // 2. 填充数据到字典
            ctemplate::TemplateDictionary root("one_question");
            root.SetValue("number", q.number);
            root.SetValue("title", q.title);
            root.SetValue("star", q.star);
            root.SetValue("desc", q.desc);       // 题目描述
            root.SetValue("pre_code", q.header); // 预设代码
            // 3. 加载模板
            ctemplate::Template *tpl = ctemplate::Template::GetTemplate(src_html, ctemplate::DO_NOT_STRIP);
            // 4. 渲染HTML
            tpl->Expand(html, &root);
        }
    };
}


