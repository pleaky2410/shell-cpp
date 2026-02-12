#ifndef TEE_BUFF_HPP
#define TEE_BUFF_HPP

#include <iostream>


class RedirectBuffer: public std::streambuf {
    public:
        RedirectBuffer(std::streambuf* orig, std::streambuf* newbuf): orig(orig), newbuf(newbuf) {}

        virtual int overflow(int c) override {
            if (c == EOF) return !EOF;
            
            bool success = true;
            if (this->orig) {
                success = (this->orig->sputc(c)) == 0;
            }

            if (this->newbuf) {
                success = success and (this->newbuf->sputc(c)) == 0;
            }

            return success;
        }

        virtual int sync() override {
            bool success = true;
            if (this->orig) {
                success = (this->orig->pubsync()) == 0;
            }

            if (this->newbuf) {
                success = success and (this->newbuf->pubsync()) == 0;
            }

            return success;
        }
    

    private:
        std::streambuf *orig, *newbuf;
    
};

#endif