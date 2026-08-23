(function () {
    "use strict";

    const $ = (selector, root = document) => root.querySelector(selector);
    const $$ = (selector, root = document) => [...root.querySelectorAll(selector)];

    function buildNavigation() {
        const nav = $(".top-nav");
        if (!nav || nav.dataset.ready === "true") return;

        const list = $("ul", nav);
        if (!list) return;

        const inner = document.createElement("div");
        inner.className = "nav-inner";
        const brand = document.createElement("div");
        brand.className = "nav-brand";
        brand.innerHTML = '<span class="brand-mark">GD</span><span>GD32 CIMC</span>';
        nav.insertBefore(inner, list);
        inner.append(brand, list);
        nav.dataset.ready = "true";
    }

    function buildPageTools() {
        if ($(".page-tools")) return;
        const tools = document.createElement("div");
        tools.className = "page-tools";
        tools.setAttribute("aria-label", "页面工具");
        tools.innerHTML = '<button class="page-tool" type="button" data-action="top" aria-label="返回顶部" title="返回顶部">↑</button>' +
            '<button class="page-tool" type="button" data-action="nav" aria-label="定位导航" title="显示导航">☰</button>';
        document.body.appendChild(tools);

        const topButton = $("[data-action=top]", tools);
        const navButton = $("[data-action=nav]", tools);
        topButton.addEventListener("click", () => window.scrollTo({ top: 0, behavior: "smooth" }));
        navButton.addEventListener("click", () => $(".top-nav")?.scrollIntoView({ behavior: "smooth", block: "start" }));
        window.addEventListener("scroll", () => tools.classList.toggle("is-scrolled", window.scrollY > 260), { passive: true });
        const update = () => $$(".page-tool", tools).forEach((button) => button.classList.toggle("visible", window.scrollY > 260));
        window.addEventListener("scroll", update, { passive: true });
        update();
    }

    function updateProgress() {
        const progress = $(".progress-bar");
        if (!progress) return;
        const top = document.documentElement.scrollTop || document.body.scrollTop;
        const height = document.documentElement.scrollHeight - document.documentElement.clientHeight;
        progress.style.width = height > 0 ? `${Math.min(100, (top / height) * 100)}%` : "0%";
    }

    function setupReveal() {
        const elements = $$('[data-reveal]');
        if (!elements.length) return;
        if (!("IntersectionObserver" in window)) {
            elements.forEach((element) => element.classList.add("is-visible"));
            return;
        }
        const observer = new IntersectionObserver((entries, instance) => {
            entries.forEach((entry) => {
                if (entry.isIntersecting) {
                    entry.target.classList.add("is-visible");
                    instance.unobserve(entry.target);
                }
            });
        }, { rootMargin: "0px 0px -8% 0px", threshold: .08 });
        elements.forEach((element) => observer.observe(element));
    }

    function setupCopyButtons() {
        $$(".copy-btn").forEach((button) => {
            button.addEventListener("click", async () => {
                const target = document.getElementById(button.dataset.target);
                if (!target) return;
                const original = button.textContent;
                try {
                    await navigator.clipboard.writeText(target.innerText);
                    button.textContent = "已复制";
                    button.classList.add("copied");
                } catch (error) {
                    button.textContent = "请手动复制";
                }
                window.setTimeout(() => {
                    button.textContent = original || "复制代码";
                    button.classList.remove("copied");
                }, 1500);
            });
        });
    }

    function setupTabs() {
        $$(".tab-btn").forEach((button) => {
            button.addEventListener("click", () => {
                const group = button.closest(".tabs");
                if (!group) return;
                $$(".tab-btn, .tab-content", group).forEach((item) => item.classList.remove("active"));
                button.classList.add("active");
                const content = group.querySelector(`#${CSS.escape(button.dataset.tab)}`);
                if (content) content.classList.add("active");
            });
        });
    }

    function setupAccordion() {
        $$(".accordion-title").forEach((title) => {
            title.setAttribute("role", "button");
            title.setAttribute("tabindex", "0");
            const toggle = () => title.parentElement.classList.toggle("open");
            title.addEventListener("click", toggle);
            title.addEventListener("keydown", (event) => {
                if (event.key === "Enter" || event.key === " ") {
                    event.preventDefault();
                    toggle();
                }
            });
        });
    }

    function setupQuiz() {
        $$(".quiz-option").forEach((option) => {
            option.addEventListener("click", () => {
                const quiz = option.closest(".quiz");
                if (!quiz) return;
                $$(".quiz-option", quiz).forEach((item) => item.classList.remove("selected"));
                option.classList.add("selected");
                $(".quiz-answer", quiz)?.classList.add("show");
            });
        });
    }

    function setupSectionNavigation() {
        const links = $$(".top-nav a[href^='#']");
        const sections = links.map((link) => $(link.getAttribute("href"))).filter(Boolean);
        if (!links.length || !sections.length) return;

        const getDocumentTop = (element) => element.getBoundingClientRect().top + window.scrollY;
        const markActive = () => {
            const checkpoint = window.scrollY + 140;
            let current = sections[0];
            sections.forEach((section) => {
                if (getDocumentTop(section) <= checkpoint) current = section;
            });
            links.forEach((link) => link.classList.toggle("active", link.getAttribute("href") === `#${current.id}`));
        };
        window.addEventListener("scroll", markActive, { passive: true });
        window.addEventListener("resize", markActive, { passive: true });
        markActive();
    }

    function setupKeyboardNavigation() {
        document.addEventListener("keydown", (event) => {
            if (event.key !== "/" || /input|textarea|select/i.test(document.activeElement?.tagName || "")) return;
            event.preventDefault();
            $(".top-nav a")?.focus();
        });
    }

    buildNavigation();
    buildPageTools();
    setupReveal();
    setupCopyButtons();
    setupTabs();
    setupAccordion();
    setupQuiz();
    setupSectionNavigation();
    setupKeyboardNavigation();
    updateProgress();
    window.addEventListener("scroll", updateProgress, { passive: true });
    window.addEventListener("resize", updateProgress, { passive: true });
})();
