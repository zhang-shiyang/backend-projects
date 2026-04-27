#pragma once

#include <iostream>
#include <string>
#include <ctemplate/template.h> 

#include"oj_model.hpp"

namespace ns_view
{
    using namespace ns_model;

    // HTML模版文件所在目录
    const std::string template_path = "./template_html/";

    // 视图层: 将数据渲染成HTML页面
    class View
    {
    public:
        View() = default;
        ~View() = default;

        // 渲染题目列表页面
        void AllExpandHtml(const std::vector<ns_model::Question> &questions, std::string *html)
        {
            // 模板文件路径
            std::string src_html = template_path + "all_questions.html";
            // 渲染数据字典
            ctemplate::TemplateDictionary root("all_questions");

            // 循环填充题目数据
            for (const auto &q : questions)
            {
                ctemplate::TemplateDictionary *sub = root.AddSectionDictionary("questions_list");
                sub->SetValue("number", q.number); 
                sub->SetValue("title", q.title);   
                sub->SetValue("star", q.star);     
            }

            // 加载模板并渲染
            ctemplate::Template *tpl = ctemplate::Template::GetTemplate(src_html, ctemplate::DO_NOT_STRIP); 
            tpl->Expand(html, &root);
        }

        // 渲染单题详情页面
        void OneExpandHtml(const ns_model::Question &q, std::string *html)
        {
            // 模板文件路径
            std::string src_html = template_path + "one_question.html";
            // 渲染数据字典
            ctemplate::TemplateDictionary root("one_question");

            // 填充单题数据
            root.SetValue("number", q.number);
            root.SetValue("title", q.title);
            root.SetValue("star", q.star);
            root.SetValue("desc", q.desc);       
            root.SetValue("pre_code", q.header); 
            
            // 加载模板并渲染
            ctemplate::Template *tpl = ctemplate::Template::GetTemplate(src_html, ctemplate::DO_NOT_STRIP);
            tpl->Expand(html, &root);
        }
    };
}