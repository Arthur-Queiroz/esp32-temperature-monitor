import { Injectable } from '@nestjs/common';
import { PrismaService } from '../prisma/prisma.service';

@Injectable()
export class TemperatureService {
  constructor(private prisma: PrismaService) {}

  async create(value: number, boardId: string) {
    return this.prisma.temperature.create({
      data: { value, boardId },
    });
  }

  async findAll() {
    return this.prisma.temperature.findMany({
      orderBy: { createdAt: 'desc' },
    });
  }

  async findLatest() {
    return this.prisma.temperature.findFirst({
      orderBy: { createdAt: 'desc' },
    });
  }
}
